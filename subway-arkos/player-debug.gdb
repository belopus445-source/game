set pagination off
set confirm off
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
run
bt 16
