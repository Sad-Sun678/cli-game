#include <notcurses/notcurses.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

struct Player {
  int y = 0;
  int x = 0;
};

// Keep the player inside the plane's bounds.
void clamp(Player& p, unsigned rows, unsigned cols) {
  if (p.y < 0) p.y = 0;
  if (p.x < 0) p.x = 0;
  if (p.y >= static_cast<int>(rows)) p.y = static_cast<int>(rows) - 1;
  if (p.x >= static_cast<int>(cols)) p.x = static_cast<int>(cols) - 1;
}

// Value-initializes every field, so partial designated initializers do not
// trip -Wmissing-field-initializers.
constexpr ncinput shortcut(uint32_t id) {
  ncinput ni{};
  ni.id = id;
  return ni;
}

// Not const: ncmenu_section::items and ncmenu_options::sections are both
// non-const pointers, so these arrays have to be mutable to bind to them.
ncmenu_item kGameItems[] = {
    {"New Game", shortcut('n')},
    {"Save", shortcut('s')},
    {nullptr, shortcut(0)},  // desc == nullptr renders a horizontal separator
    {"Quit", shortcut('q')},
};

ncmenu_item kWeaponItems[] = {
    {"Sword", shortcut('1')},
    {"Bow", shortcut('2')},
    {"Staff", shortcut('3')},
};

ncmenu_section kSections[] = {
    {"Game", sizeof(kGameItems) / sizeof(kGameItems[0]), kGameItems, shortcut('g')},
    {"Weapon", sizeof(kWeaponItems) / sizeof(kWeaponItems[0]), kWeaponItems, shortcut('w')},
};

ncmenu* make_menu(notcurses* nc) {
  ncmenu_options mopts{};
  mopts.sections = kSections;
  mopts.sectioncount = sizeof(kSections) / sizeof(kSections[0]);
  mopts.headerchannels = NCCHANNELS_INITIALIZER(0xff, 0xff, 0xff, 0x20, 0x20, 0x40);
  mopts.sectionchannels = NCCHANNELS_INITIALIZER(0xd0, 0xd0, 0xd0, 0x10, 0x10, 0x20);
  // HIDING keeps the bar invisible until a section is unrolled.
  mopts.flags = NCMENU_OPTION_HIDING;

  // Unlike ncselector, ncmenu_create() creates a *child* of the plane you pass
  // and sizes it to that plane's width, so hand it the standard plane rather
  // than a small one of our own. The parent is not consumed or destroyed.
  return ncmenu_create(notcurses_stdplane(nc), &mopts);
}

// A section is unrolled exactly when ncmenu_selected() has something to
// report, which saves us tracking open/closed state by hand.
bool menu_is_open(ncmenu* menu) {
  return ncmenu_selected(menu, nullptr) != nullptr;
}

void draw(ncplane* n, const Player& p, const char* weapon) {
  ncplane_erase(n);

  ncplane_set_fg_rgb8(n, 0x88, 0x88, 0x88);
  ncplane_putstr_yx(n, 1, 0, "move: arrows/hjkl   menu: m   quit: q");

  if (weapon != nullptr) {
    ncplane_printf_yx(n, 2, 0, "equipped: %s", weapon);
  }

  ncplane_set_fg_rgb8(n, 0x00, 0xd7, 0xaf);
  ncplane_putstr_yx(n, p.y, p.x, "@");
}

}  // namespace

int main(void) {
  notcurses_options opts{};
  opts.flags = NCOPTION_SUPPRESS_BANNERS;

  notcurses* nc = notcurses_init(&opts, stdout);
  if (nc == nullptr) {
    std::fprintf(stderr, "failed to initialize notcurses\n");
    return EXIT_FAILURE;
  }

  notcurses_mice_enable(nc, NCMICE_BUTTON_EVENT);

  ncplane* std_plane = notcurses_stdplane(nc);
  unsigned rows = 0;
  unsigned cols = 0;
  ncplane_dim_yx(std_plane, &rows, &cols);

  Player player{static_cast<int>(rows) / 2, static_cast<int>(cols) / 2};

  ncmenu* menu = make_menu(nc);
  if (menu == nullptr) {
    notcurses_stop(nc);
    std::fprintf(stderr, "failed to create menu\n");
    return EXIT_FAILURE;
  }

  const char* weapon = nullptr;
  bool running = true;
  while (running) {
    draw(std_plane, player, weapon);
    if (notcurses_render(nc) < 0) {
      break;
    }

    ncinput ni{};
    const uint32_t key = notcurses_get_blocking(nc, &ni);
    if (key == static_cast<uint32_t>(-1)) {
      break;  // input error
    }
    if (ni.evtype == NCTYPE_RELEASE) {
      continue;  // only act on press/repeat
    }

    // The menu claims arrows and Esc only while it is unrolled, so when it is
    // hidden these fall through to the player automatically.
    if (ncmenu_offer_input(menu, &ni)) {
      continue;
    }

    const bool open = menu_is_open(menu);

    switch (key) {
      case 'm':
        if (open) {
          ncmenu_rollup(menu);
        } else {
          ncmenu_unroll(menu, 0);
        }
        break;

      case NCKEY_ENTER: {
        // Returns NULL when nothing is unrolled, so this is safe either way.
        const char* item = ncmenu_selected(menu, nullptr);
        if (item != nullptr) {
          if (std::strcmp(item, "Quit") == 0) {
            running = false;
          } else if (std::strcmp(item, "New Game") == 0) {
            player = Player{static_cast<int>(rows) / 2, static_cast<int>(cols) / 2};
          } else if (std::strcmp(item, "Sword") == 0 ||
                     std::strcmp(item, "Bow") == 0 ||
                     std::strcmp(item, "Staff") == 0) {
            weapon = item;  // points into the menu's storage, valid until destroy
          }
          ncmenu_rollup(menu);
        }
        break;
      }

      case 'q':
      case 'Q':
        running = false;
        break;

      // Movement is suppressed while a section is unrolled, so the player
      // does not wander around behind an open menu.
      case NCKEY_UP:
      case 'k':
        if (!open) --player.y;
        break;
      case NCKEY_DOWN:
      case 'j':
        if (!open) ++player.y;
        break;
      case NCKEY_LEFT:
      case 'h':
        if (!open) --player.x;
        break;
      case NCKEY_RIGHT:
      case 'l':
        if (!open) ++player.x;
        break;

      case NCKEY_RESIZE:
        notcurses_refresh(nc, &rows, &cols);
        break;
      default:
        break;
    }

    ncplane_dim_yx(std_plane, &rows, &cols);
    clamp(player, rows, cols);
  }

  ncmenu_destroy(menu);  // destroys its child plane, not the standard plane
  return notcurses_stop(nc) < 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
