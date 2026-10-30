#pragma once

#include <ui_types.h>
#include <notcurses/notcurses.h>
#include <cstdio>
#include <cstdlib>

notcurses* init_ncurses(){
    notcurses_options options{};
    options.flags = NCOPTION_SUPPRESS_BANNERS;
    notcurses *terminal = notcurses_init(&options, nullptr);
    return terminal;
}

int handle_ncurses_fail_open(notcurses* terminal){
    if(terminal == nullptr){
        std::fprintf(stderr, "notcurses_init failed\n");
        return EXIT_FAILURE;
    } 
    else {
        return EXIT_SUCCESS;
    }
}

void wipe_plane(ncplane *plane){
    ncplane_erase(plane);
    ncplane_set_base(plane," ", 0 ,static_cast<uint64_t>(BackgroundColor::black) );
};

// A hidden screen root sits this far left of the terminal. It's wider than any real terminal,
// so the root stays fully off-screen even after a resize grows it.
const int HIDDEN_SCREEN_ROOT_X = -10000;

// Makes a transparent plane covering the whole terminal at 0,0, so the planes created on it
// can keep using absolute coordinates. ncplane_resize_maximize is notcurses' built-in resize
// callback: it resizes the root to match the terminal whenever the window changes size.
ncplane* create_screen_root(ncplane *main_screen, const char *name){
    unsigned terminal_rows = 0;
    unsigned terminal_cols = 0;
    ncplane_dim_yx(main_screen, &terminal_rows, &terminal_cols);
    struct ncplane_options root_options = build_ncplane_options(0, 0, static_cast<int>(terminal_rows), static_cast<int>(terminal_cols), name);
    root_options.resizecb = ncplane_resize_maximize;
    ncplane *root = ncplane_create(main_screen, &root_options);

    uint64_t transparent_channels = 0;
    ncchannels_set_fg_alpha(&transparent_channels, NCALPHA_TRANSPARENT);
    ncchannels_set_bg_alpha(&transparent_channels, NCALPHA_TRANSPARENT);
    ncplane_set_base(root, "", 0, transparent_channels);
    return root;
}

// Child planes move with their parent, so moving a root moves the whole screen.
void hide_screen_root(ncplane *root){
    ncplane_move_yx(root, 0, HIDDEN_SCREEN_ROOT_X);
}

void show_screen_root(ncplane *root){
    ncplane_move_yx(root, 0, 0);
}
