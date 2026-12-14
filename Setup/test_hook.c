#include <assert.h>
#include <stdio.h>
#include "hook.h"
int main(){
 const char *cases[]={"//startup\r\n[pd]\r\n","//startup\n[PD]\n","[pd]","\xef\xbb\xbf[pd]\r\n","//startup\n","//startup\n[If,1,[Note,\"Hello\"]]\n[pd]\n"};
 for(unsigned i=0;i<sizeof(cases)/sizeof(*cases);i++){
 char *a=editScript(cases[i],0);assert(a&&strstr(a,MARK));
 char *b=editScript(a,0);assert(b&&!strcmp(a,b));
 char *c=editScript(a,1);assert(c&&!strcmp(c,cases[i]));
 free(a);free(b);free(c);}
 assert(!editScript(MARK " altered",1));
 assert(!editScript(MARK " altered",0));
 char *upgrade=editScript(legacyBlock,0);
 assert(upgrade&&!strcmp(upgrade,snippet));free(upgrade);
 fputs(snippet,stdout);
}
