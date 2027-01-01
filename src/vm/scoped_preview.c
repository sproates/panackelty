#include "scoped_preview.h"
#include "schema.h"
#include <stdio.h>
#include <string.h>
typedef struct { char *data; size_t used,limit,work; bool cut; } Preview;
static void add(Preview *p,const char *s,size_t n)
{
    if(p->cut) return;
    size_t available=p->limit-p->used;
    if(n>available) { n=available; p->cut=true; }
    if(n) memcpy(p->data+p->used,s,n);
    p->used+=n;
}
static void text(Preview *p,const char *s) { add(p,s,strlen(s)); }
static size_t digits(const PnBigInt *n)
{
    if(!n->len) return 1;
    uint32_t top=n->limbs[n->len-1]; size_t count=1;
    while(top>=10) { top/=10; count++; }
    return (n->len-1)*9+count;
}
static void number_range(Preview *p,const PnBigInt *n,size_t begin,size_t end)
{
    size_t total=digits(n);
    for(size_t i=begin;i<end && !p->cut;i++) {
        size_t from_right=total-1-i, limb=from_right/9, place=from_right%9;
        uint32_t divisor=1; for(size_t k=0;k<place;k++) divisor*=10;
        char digit=(char)('0'+(n->len?(n->limbs[limb]/divisor)%10:0)); add(p,&digit,1);
    }
}
static void number(Preview *p,const PnBigInt *n)
{ if(n->sign<0) text(p,"-"); number_range(p,n,0,digits(n)); }
static void preview(Preview *p,const Value *v,bool display,size_t depth)
{
    if(p->cut) return;
    if(depth>=32 || ++p->work>65536) { p->cut=true; return; }
    bool named=v->kind==V_RECORD || v->kind==V_VARIANT;
    if(named || v->kind==V_ARRAY || v->kind==V_MAP || v->kind==V_SET) {
        const VMSchemaRecord *record=v->kind==V_RECORD && value_schema(v)?
            vm_schema_record(vm_schema_handle_owner(value_schema(v)),vm_schema_handle_target(value_schema(v))):NULL;
        if(record && record->opaque) { text(p,record->name); text(p,"(<opaque>)"); return; }
        if(named) { text(p,v->as.named.name); text(p,"("); }
        else text(p,v->kind==V_ARRAY?"[":v->kind==V_SET?"set{":"{");
        size_t count=named?v->as.named.count:v->as.sequence.count;
        for(size_t i=0;i<count && !p->cut;i++) {
            if(i) text(p,v->kind==V_MAP && i%2?": ":", ");
            if(v->kind==V_RECORD) { text(p,v->as.named.names[i]); text(p,": "); }
            preview(p,named?v->as.named.values[i]:v->as.sequence.items[i],true,depth+1);
        }
        text(p,named?")":v->kind==V_ARRAY?"]":"}"); return;
    }
    switch(v->kind) {
    case V_NAT: case V_INT: number(p,&v->as.integer); break;
    case V_DURATION: number(p,&v->as.integer); text(p,"ns"); break;
    case V_RAT: number(p,&v->as.rational.numerator); text(p,"/"); number(p,&v->as.rational.denominator); break;
    case V_DEC: {
        const PnBigInt *n=&v->as.decimal.coefficient; size_t count=digits(n);
        int64_t exponent=v->as.decimal.exponent;
        if(n->sign<0 || v->as.decimal.negative_zero) text(p,"-");
        if(exponent>=0) { number_range(p,n,0,count); for(int64_t i=0;i<exponent && !p->cut;i++) text(p,"0"); }
        else if((size_t)-exponent<count) { size_t split=count-(size_t)-exponent; number_range(p,n,0,split); text(p,"."); number_range(p,n,split,count); }
        else { text(p,"0."); for(size_t i=count;i<(size_t)-exponent && !p->cut;i++) text(p,"0"); number_range(p,n,0,count); }
        break;
    }
    case V_STR: if(display) text(p,"\""); add(p,(const char *)v->as.bytes.data,v->as.bytes.length); if(display) text(p,"\""); break;
    case V_BYTES:
        text(p,"bytes(");
        for(size_t i=0;i<v->as.bytes.length && !p->cut;i++) { char hex[3]; snprintf(hex,sizeof hex,"%02x",v->as.bytes.data[i]); add(p,hex,2); }
        text(p,")"); break;
    case V_BOOL: text(p,v->as.boolean?"true":"false"); break;
    case V_UNIT: text(p,"()"); break;
    case V_PATH: text(p,"<Path>"); break;
    case V_INSTANT: text(p,"<Instant>"); break;
    default: text(p,"<value>"); break;
    }
}
size_t vm_scoped_preview(const Value *value,char *output,size_t limit,bool *truncated)
{
    Preview p={.data=output,.limit=limit}; preview(&p,value,false,0);
    if(p.cut) {
        /* Remove an incomplete final UTF-8 scalar; never split its bytes. */
        size_t start=p.used;
        while(start && ((unsigned char)output[start-1]&0xc0)==0x80) start--;
        if(start) {
            unsigned char lead=(unsigned char)output[start-1];
            size_t width=lead>=0xf0?4:lead>=0xe0?3:lead>=0xc0?2:1;
            if(p.used-(start-1)<width) p.used=start-1;
        }
    }
    output[p.used]=0; *truncated=p.cut; return p.used;
}
