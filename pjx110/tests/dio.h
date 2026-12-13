#define DIO_SZ (4*N)
static int directseq(int first){
 unsigned char *a=aligned_alloc(4096,DIO_SZ),*b=aligned_alloc(4096,DIO_SZ);
 T(a&&b);
 for(int i=0;i<DIO_SZ;i++)a[i]=(i/4096*71u+i*13u+i/113u)%251;
 int f=open(M"secure/direct",first?O_CREAT|O_EXCL|O_RDWR|O_DIRECT:O_RDWR|O_DIRECT,0600);T(f>=0);
 int seq=0;
 if(first)T(ioctl(f,F2FS_IOC_SET_SEQZONE_FILE,&seq)==0);
 T(ioctl(f,F2FS_IOC_GET_SEQZONE_FILE,&seq)==0&&seq==1);
 if(first){
  T(pwrite(f,a,DIO_SZ,0)==DIO_SZ);T(fsync(f)==0);
  T(pread(f,b,DIO_SZ,0)==DIO_SZ);T(!comparepages(a,b,DIO_SZ));
  int g=open(M"secure/direct",O_RDWR);T(g>=0);
  T(!posix_fadvise(g,0,DIO_SZ,POSIX_FADV_DONTNEED));
  T(pread(g,b,DIO_SZ,0)==DIO_SZ);T(!comparepages(a,b,DIO_SZ));
  for(int i=0;i<72;i++){
   unsigned pos=((i*127)%1018)*4096+4090;
   T(pwrite(g,a+pos,37,pos)==37);
  }
  T(fsync(g)==0);T(!posix_fadvise(g,0,DIO_SZ,POSIX_FADV_DONTNEED));T(pread(g,b,DIO_SZ,0)==DIO_SZ);
  T(!comparepages(a,b,DIO_SZ));close(g);
  T(pwrite(f,a+4096*143,4096*511,4096*143)==4096*511);T(fsync(f)==0);
 }
 T(pread(f,b,DIO_SZ,0)==DIO_SZ);T(!comparepages(a,b,DIO_SZ));
 close(f);free(a);free(b);puts(first?"PASS 4 MiB SEQZONE direct/buffered multi-BIO and sparse overwrites":"PASS SEQZONE direct I/O across reboot");return 0;
}
static int holes(int first) {
 int f=open(M"secure/random",O_RDWR|(first?O_CREAT|O_EXCL:0),0600);T(f>=0);
 int seq=0;
 if(first)T(ioctl(f,F2FS_IOC_SET_SEQZONE_FILE,&seq)==0);
 T(ioctl(f,F2FS_IOC_GET_SEQZONE_FILE,&seq)==0&&seq==1);
 pattern(21);
 if(first){
  T(write(f,src,N)==N);T(fsync(f)==0);
  for(int j=0;j<6;j++){
   for(int i=0;i<256;i+=7){
    int k=((i*3+j)%256)*4096;
    memset(src+k,j+1,4096);T(pwrite(f,src+k,4096,k)==4096);
   }
   T(fsync(f)==0);T(!posix_fadvise(f,0,N,POSIX_FADV_DONTNEED));
   T(pread(f,tmp,N,0)==N);T(!comparepages(src,tmp,N));
  }
 }else{
  for(int j=0;j<6;j++)for(int i=0;i<256;i+=7)memset(src+((i*3+j)%256)*4096,j+1,4096);
  T(pread(f,tmp,N,0)==N);T(!comparepages(src,tmp,N));
 }
 close(f);puts("PASS SEQZONE discontiguous dirty-page batches");return 0;
}
