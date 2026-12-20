set pagination off
set confirm off
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGPWR nostop noprint pass
handle SIGXCPU nostop noprint pass
run
bt 10
