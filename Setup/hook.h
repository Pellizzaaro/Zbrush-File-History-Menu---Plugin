#include <string.h>
#include <stdlib.h>
#define MARK "// File History 1.7 begin"
static const char snippet[] =
MARK "\r\n"
"[If,[IExists,\"ZPlugin:File History:Recent Projects\"],\r\n"
"    [If,[MemGetSize,FH17Opened] == 0,\r\n"
"        [MemCreate,FH17Opened,1,0]\r\n"
"        [MemCreate,FH17Automatic,1,0]\r\n"
"        [IPress,\"ZPlugin:File History:Recent Projects\"]\r\n"
"    ]\r\n"
"]\r\n"
"// File History 1.7 end\r\n";
static const char legacyBlock[] =
"// Recent Shelf 1.6 begin" "\r\n"
"[If,[IExists,\"ZPlugin:Recent Shelf:Recent Projects\"],\r\n"
"    [If,[MemGetSize,RS16Opened] == 0,\r\n"
"        [MemCreate,RS16Opened,1,0]\r\n"
"        [MemCreate,RS16Automatic,1,0]\r\n"
"        [IPress,\"ZPlugin:Recent Shelf:Recent Projects\"]\r\n"
"    ]\r\n"
"]\r\n"
"// Recent Shelf 1.6 end\r\n";
static char *editScript(const char *src,int remove){
 const char *legacy=strstr(src,legacyBlock);
 if(!remove&&legacy){
  char *copy=strdup(src);if(!copy)return NULL;
  strcpy(copy+(legacy-src),legacy+strlen(legacyBlock));
  char *changed=editScript(copy,remove);free(copy);return changed;
 }
 const char *at=strstr(src,MARK);
 size_t size=strlen(src),n=strlen(snippet);
 if(at){
 if(strncmp(at,snippet,n)||strstr(at+n,MARK))return NULL;
 if(!remove)return strdup(src);
 char *result=strdup(src);
 if(result)strcpy(result+(at-src),at+n);
 return result;
 }
 if(remove)return strdup(src);
 if(strstr(src,"FH17Automatic"))return NULL;
 const char *start=src;
 if(size>=3&&!memcmp(src,"\xef\xbb\xbf",3))start+=3;
 at=start;
 while(*at){
 const char *t=at;
 while(*t==' '||*t=='\t')t++;
 if(t[0]=='['&&(t[1]=='p'||t[1]=='P')&&(t[2]=='d'||t[2]=='D')&&t[3]==']')break;
 const char *nl=strchr(at,'\n');
 if(!nl){at=src+size;break;}
 at=nl+1;
 }
 size_t pre=at-src;
 char *result=malloc(size+n+4);
 if(!result)return NULL;
 memcpy(result,src,pre);
 if(at!=start&&at[-1]!='\n'){result[pre++]='\r';result[pre++]='\n';}
 memcpy(result+pre,snippet,n);strcpy(result+pre+n,at);return result;
}
