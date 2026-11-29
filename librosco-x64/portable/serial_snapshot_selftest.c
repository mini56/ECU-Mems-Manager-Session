#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
typedef struct {size_t count;} adapter_list;
static bool setup_ok,dos_ok,setup_resource,dos_resource,order_ok;
static unsigned calls,orders;
static bool enumerate_setup(adapter_list *l,bool *ok){++calls;*ok=setup_ok;l->count+=2;return !setup_resource;}
static bool enumerate_dos(adapter_list *l,bool *ok){++calls;*ok=dos_ok;l->count+=1;return !dos_resource;}
static bool normalize(const char *p,char port[16]){if(!p||strcmp(p,"COM99"))return false;strcpy(port,p);return true;}
static bool order(adapter_list *l,const char *p){char port[16];++orders;if(!order_ok)return false;if(normalize(p,port))++l->count;return true;}
#include "snapshot.inc"
static int checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL case %u: %s\n",i,#x);}}while(0)
int main(void){
 const struct {bool setup,dos,sres,dres,order;const char *preferred;bool result;size_t count;unsigned calls,orders;} cases[]={
 {true,true,false,false,true,"COM99",true,4,2,1},
 {true,false,false,false,true,NULL,true,3,2,1},
 {false,true,false,false,true,NULL,true,3,2,1},
 {false,false,false,false,true,"COM99",true,1,2,1},
 {false,false,false,false,true,NULL,false,3,2,0},
 {false,false,false,false,true,"BAD",false,3,2,0},
 {false,false,true,false,true,"COM99",false,2,1,0},
 {false,false,false,true,true,"COM99",false,3,2,0},
 {false,false,false,false,false,"COM99",false,0,2,1},
 {true,true,false,false,false,"COM99",false,3,2,1}
 };
 for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i){
 adapter_list l={0};setup_ok=cases[i].setup;dos_ok=cases[i].dos;setup_resource=cases[i].sres;dos_resource=cases[i].dres;order_ok=cases[i].order;calls=orders=0;
 bool ok=snapshot(&l,cases[i].preferred);
 CHECK(ok==cases[i].result);CHECK(l.count==cases[i].count);CHECK(calls==cases[i].calls);CHECK(orders==cases[i].orders);
 }
 printf("%d/%d checks\n",checks-failures,checks);return failures!=0;
}
