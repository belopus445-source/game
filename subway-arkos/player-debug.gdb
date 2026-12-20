set pagination off
set confirm off
handle SIGSEGV stop print nopass
handle SIGABRT stop print nopass
handle SIGPWR nostop noprint pass
handle SIGXCPU nostop noprint pass
break ss_player
run
# Trace guest library requests only during player startup, not the ELF audit.
break __loader_dlopen
commands
silent
if $x0
  printf "dlopen %s\n", (char*)$x0
end
continue
end
break __loader_dlsym
commands
silent
if $x1
  printf "dlsym %s\n", (char*)$x1
end
continue
end
continue
bt 8
