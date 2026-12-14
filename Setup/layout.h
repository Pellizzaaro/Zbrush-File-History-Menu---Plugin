/* 1 = ZStartup, 2 = ZData. Prefer the existing plug-in directory. */
static int sharedLayout(int startupPlugins,int dataPlugins,int startup,int data){
 if(startupPlugins)return 1;
 if(dataPlugins)return 2;
 if(startup)return 1;
 return data?2:0;
}
static int defaultShared(int year,int minor,int hasStartup,int hasData){
 if(year>=2018&&year<=2099)return year<2026||(year==2026&&minor==0&&hasStartup);
 return hasStartup||hasData;
}
