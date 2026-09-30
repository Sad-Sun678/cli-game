// Scratch test bed for the dialog text loader. Not part of the game.
// Build and run with: make run-dialog_test

#include <iostream>
#include <fstream>
#include <unordered_map>

void stream_file(){
    std::unordered_map<std::string, std::string> dialog_map;
    std::cout << "Opening File" << std::endl;
    std::ifstream dialog_file("src/dialog_text.txt"); 
    std::string buffer;
    while(std::getline(dialog_file,buffer)){
        if (buffer.find('=') != std::string::npos){
            size_t delim_pos = buffer.find('=');
            std::string key = buffer.substr(0,delim_pos);
            std::string value = buffer.substr(delim_pos + 1);
            dialog_map.emplace(key,value);
        }
    }
    for(std::pair key_value_pair : dialog_map){
        std::cout << key_value_pair.first << ":" << key_value_pair.second << "\n";
    }
}
int main() {
    stream_file();
    std::cout<<"Finished"<<std::endl;
    return 0;
}
