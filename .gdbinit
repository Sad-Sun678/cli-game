# Project gdb settings. debug.sh loads this with -x. To have plain `gdb` load it
# too, add this line to ~/.gdbinit:
#   add-auto-load-safe-path ~/Cpp/cli-game/.gdbinit

# `step` goes over these standard library calls instead of into them.
# Deliberately not a blanket "skip all of std": that would also skip lambdas called
# through std::function (on_click, ButtonBinding::function), since gdb skips
# everything a skipped function calls. Stepping into one of those still walks
# about five lines of std_function.h / invoke.h before reaching the lambda body.
skip -rfu ^std::vector<
skip -rfu ^std::__cxx11::basic_string<
skip -rfu ^std::allocator<
skip -rfu ^std::unique_ptr<
skip -rfu ^std::shared_ptr<
skip -rfu ^std::move<
skip -rfu ^std::forward<
skip -rfu ^std::_Function_base::
skip -rfu ^__gnu_cxx::__normal_iterator<

# Print structs one member per line instead of all on one line.
set print pretty on

# ASan settings for programs gdb starts with `run` (debug.sh sets these itself).
#   abort_on_error=1: an ASan error stops in gdb right where it happened.
#   detect_leaks=0:   the leak checker can't run under a debugger and errors out at exit.
set environment ASAN_OPTIONS=abort_on_error=1:detect_leaks=0
