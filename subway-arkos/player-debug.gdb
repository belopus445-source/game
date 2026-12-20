set pagination off
set confirm off
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
# Boehm GC uses SIGPWR/SIGXCPU for stop/restart of its own threads.
handle SIGPWR nostop noprint pass
handle SIGXCPU nostop noprint pass
run
bt 16
