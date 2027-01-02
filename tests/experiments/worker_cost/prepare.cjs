// Instrument a disposable exported tree. Exact anchors refuse silent observer drift.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);assert.ok(root!==process.cwd());
const header=fs.readFileSync(path.join(__dirname,'observer.h'),'utf8');
function once(s,from,to){assert.equal(s.split(from).length,2,from);return s.replace(from,to);}
for(const [file,type,v] of [['process_async.c','VMProcess','process'],['root_read.c','VMRootRead','read'],['console_write.c','VMConsoleWrite','operation']]) {
 const p=path.join(root,'src/vm',file);let s=fs.readFileSync(p,'utf8');
 s=once(s,'#include "platform.h"',`#include "platform.h"\n#define DIAG_COMPONENT "${file}"\n${header}`);
 s=once(s,`struct ${type} {`,`struct ${type} {\n    uint64_t diag_finished; bool diag_observed;`);
 s=once(s,`    ${type} *${v} = context;`,`    ${type} *${v} = context;\n    uint64_t diag_start=diag_now();`);
 // Only the worker's first completion assignment, before publishing done.
 const marker=`    ${v}->done = true;`;const at=s.indexOf(marker);assert.ok(at>0);
 s=s.slice(0,at)+`    ${v}->diag_finished=diag_now();\n    diag_add(0,${v}->diag_finished-diag_start);\n`+s.slice(at);
 // Only the public poll, under the operation mutex; destruction may also read done.
 const poll=`    bool done = ${v}->done;`;const pos=s.indexOf(poll);assert.ok(pos>at);
 s=s.slice(0,pos)+poll+`\n    if(done && ${v}->diag_finished && !${v}->diag_observed) {\n        diag_add(1,diag_now()-${v}->diag_finished); ${v}->diag_observed=true;\n    }`+s.slice(pos+poll.length);
 fs.writeFileSync(p,s);
}
{
 const p=path.join(root,'src/vm/execute.c');let s=fs.readFileSync(p,'utf8');
 s=once(s,'#include "platform.h"',`#include "platform.h"\n#define DIAG_COMPONENT "execute.c"\n${header}`);
 const idle=s.includes('(void)host_completion_wait(observed, 1);')?'(void)host_completion_wait(observed, 1);':'struct timespec pause={0,1000000}; nanosleep(&pause,NULL);';
 s=once(s,idle,'uint64_t diag_start=diag_now();\n                    '+idle+'\n                    diag_add(2,diag_now()-diag_start);');fs.writeFileSync(p,s);
}
{
 const p=path.join(root,'src/vm/scoped_run.c');let s=fs.readFileSync(p,'utf8');
 s=once(s,'#include "scoped_run.h"',`#include "scoped_run.h"\n#define DIAG_COMPONENT "scoped_run.c"\n${header}`);
 const from='    if(!clock_ticks(&now) || !vm_worker_scope_pump(run->owner,now,steps)) { run->error="VM trap: worker owner failed"; return true; }';
 s=once(s,from,'    uint64_t diag_start=diag_now();\n'+from+'\n    diag_add(0,diag_now()-diag_start);');fs.writeFileSync(p,s);
}
