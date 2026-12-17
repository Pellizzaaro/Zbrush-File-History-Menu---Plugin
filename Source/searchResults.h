/* Build a temporary view of references, not a new collection or history.
   Same-path hits are deduplicated, preferring a real collection membership
   over the recent-history entry. Keep the source owner paired with the row. */
static Membership searchHits[MAX_VIEW_FILES];
static int compareSearchHits(const void *a,const void *b){
 const Membership *x=a,*y=b;
 int path=_wcsicmp(x->file.path,y->file.path);
 if(path)return path;
 int first=x->project<0?128:x->project,second=y->project<0?128:y->project;
 return first-second;
}
static int gatherSearchHits(int scope){
 int n=0;
 for(int j=0;j<projects.used;j++){
  Membership link=projects.links[j];
  if(scope>=0&&!inBranch(link.project,scope))continue;
  if(!fileNameMatches(link.file.path,query))continue;
  searchHits[n++]=link;
 }
 if(scope==GLOBAL_SEARCH_SCOPE){
  for(int j=0;j<recentCount;j++)if(fileNameMatches(recent[j].path,query))
   searchHits[n++]=(Membership){-1,recent[j]};
 }
 qsort(searchHits,n,sizeof(*searchHits),compareSearchHits);
 int kept=0;
 for(int j=0;j<n;j++){
  if(kept&&!_wcsicmp(searchHits[kept-1].file.path,searchHits[j].file.path)){
   if(CompareFileTime(&searchHits[j].file.stamp,&searchHits[kept-1].file.stamp)>0)
    searchHits[kept-1].file.stamp=searchHits[j].file.stamp;
   continue;
  }
  searchHits[kept++]=searchHits[j];
 }
 for(int j=0;j<kept;j++)if(searchHits[j].project>=0){
  for(int r=0;r<recentCount;r++)if(!_wcsicmp(recent[r].path,searchHits[j].file.path)){
   searchHits[j].file.stamp=recent[r].stamp;break;
  }
 }
 return kept;
}
static void buildSearchView(int scope){
 searchTotal=gatherSearchHits(GLOBAL_SEARCH_SCOPE);
 count=scope==GLOBAL_SEARCH_SCOPE?searchTotal:gatherSearchHits(scope);
 for(int j=0;j<count;j++){
  items[j]=searchHits[j].file;
  fileOwners[j]=searchHits[j].project;
 }
}
