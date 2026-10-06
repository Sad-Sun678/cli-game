#pragma once

#include <ui_types.h>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <vector>
struct Question {
    Prompt key;
    std::string text;
};
struct DialogBox {
    GameScreens screen_key;
    Question question;
    Rect rect;
    std::vector<UiInteractable> buttons;
    ncplane *panel;
    bool open = false;
};

struct TextStorage {
    std::unordered_map<GameScreens, std::unordered_map<std::string,std::string>> nested_text_map;
};

struct DialogManager {
    std::unordered_map<GameScreens, std::unordered_map<Prompt, DialogBox>> dialog_box;
    std::vector<TextStorage> game_text;
};

struct TextParts{
    GameScreens screen_key;
    std::string prompt_key;
    std::string prompt_value;
};


void check_malformed_line(size_t &first_delim_pos, size_t &second_delim_pos, std::string &line){
    if (first_delim_pos == std::string::npos || second_delim_pos == std::string::npos ||
        second_delim_pos < first_delim_pos) {
        throw std::runtime_error("Malformed dialog line: " + line);
    }    
}

bool validate_dialog_key(std::string &key_string, TextStorage &text_storage){
    for(auto& nested_map : text_storage.nested_text_map){
        for(auto& dialog_map : nested_map.second){
            if(dialog_map.first == key_string){
                return true;
            }
        }
    }
    return false; 
}

void init_dialog_panel(ncplane *screen, DialogBox &dialog) {
    struct ncplane_options dialog_plane_opts = init_ncplane_options(dialog.rect.position.y, dialog.rect.position.x, dialog.rect.size.rows, dialog.rect.size.cols, "");
    ncplane *dialog_plane = ncplane_create(screen, &dialog_plane_opts);
    dialog.panel = dialog_plane;
}

void draw_dialog_panel(DialogBox &dialog) {
    uint64_t panel_color NCCHANNELS_INITIALIZER(255, 255, 255, 0, 100, 0);
    ncplane_set_base(dialog.panel, " ", 0, panel_color);
    ncplane_putstr_yx(dialog.panel, 0, 2, dialog.question.text.c_str());
    for (size_t i = 0; i < dialog.buttons.size(); i++) {
        const auto &button = dialog.buttons[i];
        ncplane_putstr_yx(dialog.panel, button.position_in_panel.y, button.position_in_panel.x,
                          button.label.c_str());
    }
    ncplane_move_top(dialog.panel);
}

// Turns the screen name at the start of a dialog file line into its GameScreens value.
GameScreens screen_from_name(const std::string &screen_name) {
    if (screen_name == "garden") {
        return GameScreens::garden;
    }
    throw std::runtime_error("Unknown screen name in dialog file: " + screen_name);
}

TextParts parse_dialog_file_line(std::string &line) {
    //dialog file schema is { screen_name|prompt_key=text_value }
    TextParts text_parts;
    
    size_t first_delim_pos = line.find('|');
    size_t second_delim_pos = line.find('=');

    check_malformed_line(first_delim_pos,second_delim_pos,line);

    size_t prompt_key_start = first_delim_pos + 1;
    size_t prompt_key_length = second_delim_pos - prompt_key_start;

    text_parts.screen_key = screen_from_name(line.substr(0, first_delim_pos));
    text_parts.prompt_key = line.substr(prompt_key_start, prompt_key_length);
    text_parts.prompt_value = line.substr(second_delim_pos + 1);

    return text_parts;
}

std::vector<TextParts> parse_file_into_text_parts(const std::string &filename){
    std::ifstream dialog_file(filename);
    std::string buffer;
    if(dialog_file.is_open()){
        std::vector<TextParts> all_text_parts;
        while (std::getline(dialog_file, buffer)) {
            if(buffer.find('|') != std::string::npos && buffer.find('=') != std::string::npos){
                all_text_parts.push_back(parse_dialog_file_line(buffer));
            }
        }
        if(all_text_parts.empty()){
            throw std::runtime_error("Dialog text file empty or no text found in file");
        }
        return all_text_parts;
    }
    throw std::runtime_error("Dialog text file failed to open.");
};

TextStorage init_text_storage(const std::string &filename) {
    TextStorage text_storage;
    std::vector<TextParts> all_text_parts = parse_file_into_text_parts(filename);
    for (const TextParts &text_parts : all_text_parts) {
        text_storage.nested_text_map[text_parts.screen_key][text_parts.prompt_key] = text_parts.prompt_value;
    }

    return text_storage;
}

void init_dialog_buttons(DialogBox &dialog) {
    CellPosition yes_pos;
    CellPosition no_pos;
    yes_pos.x = dialog.rect.size.cols / 4;
    yes_pos.y = 2;

    no_pos.x = dialog.rect.size.cols / 4 * 3;
    no_pos.y = 2;

    UiInteractable yes_button = {yes_pos, "Y", true};
    UiInteractable no_button = {no_pos, "N", true};

    dialog.buttons.push_back(yes_button);
    dialog.buttons.push_back(no_button);
}

void hide_dialog_panel(DialogBox &dialog) {
    ncplane_move_bottom(dialog.panel);
    ncplane_erase(dialog.panel);
    dialog.open = false;
}

int get_clicked_dialog_button_index(DialogBox &dialog, CellPosition clicked_pos) {
    int index_clicked = -1;
    for (size_t i = 0; i < dialog.buttons.size(); i++) {
        if (dialog.buttons[i].enabled) {
            const UiInteractable &button = dialog.buttons[i];
            if (clicked_pos.x == button.position_in_panel.x &&
                clicked_pos.y == button.position_in_panel.y) {
                index_clicked = static_cast<int>(i);
            }
        }
    }
    return index_clicked;
};

Question init_question_obj(Prompt key, std::string text){
    Question question = {
        .key = key,
        .text = text
    };
    return question;
}


DialogBox init_dialog_box_obj(std::pair<std::string, std::string> &text_map, CellPosition screen_pos) {
    DialogBox dialog;
    dialog.question = init_question_obj(string_to_prompt(text_map.first), text_map.second);
    dialog.rect.size = {4, static_cast<int>(dialog.question.text.length()) + 4};
    dialog.rect.position = screen_pos;
    return dialog;
}

void handle_dialog_draws(DialogManager &dialog_manager) {
    for(std::pair<const GameScreens, std::unordered_map<Prompt, DialogBox>> &dialog_map : dialog_manager.dialog_box){
        for (std::pair<const Prompt, DialogBox> &kv_pair : dialog_map.second) {
            if (kv_pair.second.open) {
                draw_dialog_panel(kv_pair.second);
            } else {
                ncplane_move_bottom(kv_pair.second.panel);
            }
        }
    }
}

void fill_manager_game_text(std::vector<std::string> const &dialog_filenames, DialogManager &dialog_manager ){
    for (size_t i = 0; i < dialog_filenames.size(); i++) {
        try {
            dialog_manager.game_text.push_back(init_text_storage(dialog_filenames[i]));
        } catch (const std::runtime_error &e) {
            std::cerr << "Error encountered: " << e.what() << "current-file:" << dialog_filenames[i] << std::endl;
        }
    }    
}

void assign_dialog_boxes_to_manager(DialogManager &dialog_manager){
    for (size_t i = 0; i < dialog_manager.game_text.size(); i++) {
        for (auto &[screen_key, prompts] : dialog_manager.game_text[i].nested_text_map) {
            for (auto &[prompt_key, prompt_text] : prompts) {
                // Hardcoded position for now.
                std::pair<std::string, std::string> text_map = {prompt_key, prompt_text};
                DialogBox dialog_box = init_dialog_box_obj(text_map, {10, 0});
                dialog_box.screen_key = screen_key;
                init_dialog_buttons(dialog_box);
                dialog_manager.dialog_box[screen_key][dialog_box.question.key] = dialog_box;

            }
        }
    }    
};

DialogManager init_dialog_manager(std::vector<std::string> const &dialog_filenames) {
    DialogManager dialog_manager;

    fill_manager_game_text(dialog_filenames,dialog_manager);
    assign_dialog_boxes_to_manager(dialog_manager);

    return dialog_manager;
}

void register_dialog_boxes(ncplane *screen, DialogManager &dialog_manager){
    for (auto &[screen_key, dialog_boxes] : dialog_manager.dialog_box) {
        for (auto &[dialog_key, dialog] : dialog_boxes) {
            init_dialog_panel(screen, dialog);
        }
    }
}
