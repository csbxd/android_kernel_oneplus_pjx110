static int comparepages(const unsigned char *a,const unsigned char *b,int n){
 int count=0,total=0;
 for(int j=0;j<n;j+=4096){
  int mismatch=0;
  for(int i=0;i<4096;i++)if(a[j+i]!=b[j+i]){if(!mismatch&&count<6)printf("different page %d, first mismatch +%d expected=%u actual=%u\n",j/4096,i,a[j+i],b[j+i]);mismatch++;}
  if(mismatch)count++;
  total+=mismatch;
 }
 if(count)printf("MISMATCH %d pages %d bytes\n",count,total);
 return count;
}
