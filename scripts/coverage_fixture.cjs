'use strict';
const fs=require('node:fs');
const {spawn}=require('node:child_process');
const delay=ms=>new Promise(resolve=>setTimeout(resolve,ms));
// A native test peer is outside Panack execution, not an unregistered Panack child.
// Always reap it, including startup, assertion and collection failures.
async function withPeer(executable,args,portFile,logFile,action,timeoutMs=5000) {
  const log=fs.openSync(logFile,'w');
  let child;
  try { child=spawn(executable,args,{stdio:['ignore',log,log]}); }
  finally { fs.closeSync(log); }
  let failure,ended=false;
  const closed=new Promise(resolve=>{
    child.once('error',error=>{failure=error;});
    child.once('close',()=>{ended=true;resolve();});
  });
  try {
    const deadline=Date.now()+timeoutMs;
    let port;
    while(!port) {
      if(failure) throw failure;
      if(ended) throw Error('Coverage peer exited before becoming ready; see '+logFile);
      if(fs.existsSync(portFile)) {
        const text=fs.readFileSync(portFile,'utf8').trim();
        if(text) {
          if(!/^[0-9]+$/.test(text) || Number(text)<1 || Number(text)>65535) throw Error('Invalid coverage peer port');
          port=Number(text);
        }
      }
      if(!port) {
        if(Date.now()>=deadline) throw Error('Coverage peer startup timed out; see '+logFile);
        await delay(20);
      }
    }
    return await action(port);
  } finally {
    if(!ended) child.kill('SIGTERM');
    let timer;
    try {
      await Promise.race([closed,new Promise(resolve=>{timer=setTimeout(resolve,1000);})]);
      if(!ended) { child.kill('SIGKILL'); await closed; }
    } finally { clearTimeout(timer); }
  }
}
module.exports={withPeer};
