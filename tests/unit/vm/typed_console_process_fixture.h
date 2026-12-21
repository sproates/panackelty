#ifndef PANACKELTY_TYPED_CONSOLE_PROCESS_FIXTURE_H
#define PANACKELTY_TYPED_CONSOLE_PROCESS_FIXTURE_H
#include "typed_filesystem_fixture.h"
#include "console_read.h"
#include "console_write.h"
#include "process_async.h"
static bool typed_process_arguments(Value **args,const char *command)
{
    Value *words[]={value_data(V_STR,(const uint8_t *)"-c",2),value_data(V_STR,(const uint8_t *)command,strlen(command))};
    args[0]=value_data(V_PATH,(const uint8_t *)"/bin/sh",7);
    if(words[0]&&words[1])args[1]=value_sequence(V_ARRAY,words,2);
    release(words[0]);release(words[1]);
    args[2]=value_data(V_BYTES,(const uint8_t *)"",0);args[3]=value_data(V_PATH,(const uint8_t *)"/",1);
    args[4]=value_sequence(V_ARRAY,NULL,0);args[5]=value_size(30000000000ULL);
    if(args[5])args[5]->kind=V_DURATION;
    args[6]=value_size(8192);
    for(size_t i=0;i<7;i++)if(!args[i])return false;
    return true;
}
#endif
