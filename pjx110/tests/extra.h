static int verified_file(void) {
 int f=open(M"sealed",O_CREAT|O_RDWR,0600);T(f>=0);pattern(73);
 T(write(f,src,N)==N);T(fsync(f)==0);T(close(f)==0);
 f=open(M"sealed",O_RDONLY);T(f>=0);
 struct fsverity_enable_arg v={.version=1,.hash_algorithm=FS_VERITY_HASH_ALG_SHA256,.block_size=4096};
 T(ioctl(f,FS_IOC_ENABLE_VERITY,&v)==0);
 struct fsverity_digest *digest=calloc(1,96);
 digest->digest_size=64;
 T(ioctl(f,FS_IOC_MEASURE_VERITY,digest)==0 && digest->digest_size==32);
 free(digest);T(close(f)==0);
 f=open(M"sealed",O_WRONLY);T(f<0);
 struct statx sx={0};T(statx(AT_FDCWD,M"sealed",0,STATX_ALL,&sx)==0);
 T((sx.stx_attributes_mask&STATX_ATTR_VERITY)&&(sx.stx_attributes&STATX_ATTR_VERITY));
 f=open(M"sealed",O_RDONLY);T(f>=0);T(!posix_fadvise(f,0,N,POSIX_FADV_DONTNEED));
 T(read(f,tmp,N)==N);T(!memcmp(src,tmp,N));close(f);
 puts("PASS enable and measure fs-verity, immutable read and statx");return 0;
}
static int worker(int k) {
 char path[30],other[30];snprintf(path,30,M"worker-%d",k);snprintf(other,30,M"commit-%d",k);
 pattern(k);
 for(int j=0;j<26;j++){
  int fd=open(path,O_RDWR|O_CREAT|O_EXCL,0600);T(fd>=0);
  src[0]=j;T(write(fd,src,65536)==65536);
  T(fdatasync(fd)==0);T(rename(path,other)==0);
  T(!posix_fadvise(fd,0,65536,POSIX_FADV_DONTNEED));T(pread(fd,tmp,65536,0)==65536);
  T(!memcmp(src,tmp,65536));
  if(j%9==0)T(ioctl(fd,F2FS_IOC_WRITE_CHECKPOINT)==0);
  close(fd);
 }
 T(unlink(other)==0);return 0;
}
static int concurrent(void) {
 for(int k=0;k<4;k++){
  pid_t id=fork();T(id>=0);if(!id)_exit(worker(k));
 }
 for(int j=0;j<4;j++){int st=0;T(wait(&st)>0 && WIFEXITED(st)&&!WEXITSTATUS(st));}
 puts("PASS 4 workers, 104 fdatasync/rename/read transactions with parallel checkpoints");return 0;
}
static int smallvol(void){
 const char *opt="background_gc=off";
 int disk=open(DEV,O_RDWR|O_DIRECT);T(disk>=0);
 int img=open("/small",O_RDONLY);T(img>=0);
 ssize_t n;
 while((n=read(img,src,N))>0)T(write(disk,src,n)==n);
 T(!n);T(close(img)==0);T(fsync(disk)==0);
 T(mount(DEV,"/mnt","f2fs",0,opt)==0);
 T(seqtest(M"seq")==0);
 T(verified_file()==0);
 int f=open(M"durable",O_RDWR|O_CREAT|O_EXCL,0600);T(f>=0);
 T(ioctl(f,F2FS_IOC_WRITE_CHECKPOINT)==0);
 pattern(177);T(write(f,src,N)==N);T(fsync(f)==0);
 /* No clean unmount or explicit checkpoint in the captured image. */
 const size_t bytes=128UL<<20;
 unsigned char *saved=aligned_alloc(4096,bytes);T(saved);
 T(pread(disk,saved,bytes,0)==(ssize_t)bytes);close(f);T(umount("/mnt")==0);
 T(pwrite(disk,saved,bytes,0)==(ssize_t)bytes);free(saved);T(fsync(disk)==0);T(close(disk)==0);
 T(mount(DEV,"/mnt","f2fs",0,opt)==0);
 f=open(M"durable",O_RDONLY);T(f>=0);T(read(f,tmp,N)==N);T(!memcmp(tmp,src,N));close(f);
 puts("PASS simulated unclean remount from a post-fsync snapshot");
 f=open(M"full",O_WRONLY|O_CREAT|O_EXCL,0600);T(f>=0);unsigned int i;
 for(i=0;i<130;i++){n=write(f,src,N);if(n<0)break;T(n>0);}
 T(n<0 && errno==ENOSPC);T(close(f)==0);T(unlink(M"full")==0);
 f=open(M"durable",O_RDWR);T(f>=0);T(ioctl(f,F2FS_IOC_WRITE_CHECKPOINT)==0);T(pread(f,tmp,N,0)==N);T(!memcmp(tmp,src,N));close(f);
 T(seqtest(M"seq")==0);T(umount("/mnt")==0);
 puts("PASS ENOSPC clean-up and write after reclaim");return 0;
}
