// Independently assembled v10 control flow with a verified, untaken RETURN.
module.exports = function falloff(tail) {
  const u32 = n => {const b=Buffer.alloc(4); b.writeUInt32BE(n); return b;};
  const schema = Buffer.concat([...[0,1,0,0,1].map(u32), Buffer.from([0]),
    u32(12), u32(0xffffffff), u32(0), u32(0), u32(0)]);
  const functions = Buffer.concat([...[1,0,0,0,0,0,0].map(u32), Buffer.from([0])]);
  return Buffer.concat([Buffer.from('50414e41434b424300000a0001','hex'),
    ...[schema, functions, Buffer.alloc(12)].flatMap(b => [u32(b.length),b]),
    Buffer.from('00046d61696e000000000003130000000214'+tail,'hex')]);
};
