/* Queries are bounded to 63 characters; filenames can be longer. Keep ordinary
   Latin searches deterministic, including accented Portuguese names, and use
   the system's linguistic comparison for other scripts. */
static int querySpace(wchar_t c){
 return c==L' '||c==L'\t'||c==L'\r'||c==L'\n'||c==0x00a0;
}
static void trimQuery(wchar_t out[64],const wchar_t *input){
 while(querySpace(*input))input++;
 size_t n=wcslen(input);
 while(n&&querySpace(input[n-1]))n--;
 if(n>63)n=63;
 wmemmove(out,input,n);out[n]=0;
}
static wchar_t foldSearchChar(wchar_t c){
 if(c>=L'A'&&c<=L'Z')return c+L'a'-L'A';
 if(c>=0x00c0&&c<=0x00de&&c!=0x00d7)c+=0x20;
 switch(c){
 case 0x00e0:case 0x00e1:case 0x00e2:case 0x00e3:case 0x00e4:case 0x00e5:return L'a';
 case 0x00e7:return L'c';
 case 0x00e8:case 0x00e9:case 0x00ea:case 0x00eb:return L'e';
 case 0x00ec:case 0x00ed:case 0x00ee:case 0x00ef:return L'i';
 case 0x00f1:return L'n';
 case 0x00f2:case 0x00f3:case 0x00f4:case 0x00f5:case 0x00f6:case 0x00f8:return L'o';
 case 0x00f9:case 0x00fa:case 0x00fb:case 0x00fc:return L'u';
 case 0x00fd:case 0x00ff:return L'y';
 default:return c;
 }
}
static int foldSearchText(const wchar_t *input,wchar_t *out,size_t capacity){
 int simple=1;size_t n=0;
 for(;*input&&n+1<capacity;input++){
  wchar_t c=*input;
  if(c>=0x0300&&c<=0x036f)continue;
  c=foldSearchChar(c);
  if(c>127)simple=0;
  out[n++]=c;
 }
 out[n]=0;
 return simple;
}
static int collectionNameMatches(const wchar_t *name,const wchar_t *query){
 if(!*query)return 1;
 if(!*name)return 0;
 wchar_t a[260],b[64];
 int simpleName=foldSearchText(name,a,260),simpleQuery=foldSearchText(query,b,64);
 if(*b&&wcsstr(a,b))return 1;
 if(simpleName&&simpleQuery)return 0;
#ifdef _WIN32
 return FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,FIND_FROMSTART|NORM_IGNORECASE|NORM_IGNORENONSPACE,
   name,(int)wcslen(name),query,(int)wcslen(query),NULL,NULL,NULL,0)>=0;
#else
 return 0;
#endif
}

static int fileNameMatches(const wchar_t *path,const wchar_t *query){
 const wchar_t *leaf=wcsrchr(path,L'\\');
 return collectionNameMatches(leaf?leaf+1:path,query);
}
