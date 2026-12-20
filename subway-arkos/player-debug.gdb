set pagination off
set confirm off
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGPWR nostop noprint pass
handle SIGXCPU nostop noprint pass
handle SIGALRM stop print nopass
run
thread 1
bt 12
