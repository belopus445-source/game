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
python
for t in gdb.selected_inferior().threads():
    if t.name and any(n in t.name for n in ('Gfx','Render','UnityMain','SSHandler','Swappy')):
        t.switch()
        fs=[]; f=gdb.newest_frame()
        while f and len(fs)<10:
            fs.append(f.name() or '?'); f=f.older()
        print('STACK %s: %s' % (t.name,' -> '.join(fs)))
end
