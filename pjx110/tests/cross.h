/* Exercise the actual two kernels against the same *disposable* NVMe image. */
static int cross(int stage) {
 const char *device="/dev/nvme0n1";
 const char *opts="background_gc=off,inlinecrypt,compress_layout=fixed-output,compress_algorithm=lz4,compress_log_size=2,compress_mode=user,fsync_mode=nobarrier";
 for(int i=0;i<100 && access(device,F_OK);i++)usleep(50000);
 T(!access(device,F_OK));
 T(mount(device,"/mnt","f2fs",0,opts)==0);
 T(readval("/sys/fs/f2fs/nvme0n1/features")==0);
 T(sysval("/sys/fs/f2fs/features/may_compress","1")==0);
 T(sysval("/sys/fs/f2fs/features/may_set_compr_fl","1")==0);
 T(stage>=1 && stage<=3);
 printf("CROSS STAGE %d\n",stage);
 if(stage==1){
  T(basic(0)==0);T(verified_file()==0);T(compact(M"old.odex",2)==0);T(cryptfile(1)==0);T(dedup()==0);
 }else{
  int f=open(M"sealed",O_RDONLY);T(f>=0);pattern(73);T(read(f,tmp,N)==N);T(!memcmp(src,tmp,N));T(close(f)==0);
  T(cryptfile(0)==0);T(readdup()==0);
  if(stage==2){
   pattern(10);memset(src+8192,0,4096);memcpy(src+131072,"hello",5);memset(src+262144,'k',4096);memcpy(src,"yes",3);T(reread()==0);
   T(readcomp(M"old.odex",2)==0);mixed=1;
   T(directseq(1)==0);T(holes(1)==0);
   T(compact(M"new.odex",2)==0);T(dedup()==0);T(concurrent()==0);
   f=open(M"secure/seqzone",O_RDWR);T(f>=0);
   pattern(13);T(pwrite(f,"xyz",3,4095)==3);T(fsync(f)==0);memcpy(src+4095,"xyz",3);T(!posix_fadvise(f,0,N,POSIX_FADV_DONTNEED));T(pread(f,tmp,N,0)==N);T(!comparepages(src,tmp,N));
   pattern(13);T(pwrite(f,src+4095,3,4095)==3);T(fsync(f)==0);T(!posix_fadvise(f,0,N,POSIX_FADV_DONTNEED));T(pread(f,tmp,N,0)==N);T(!comparepages(src,tmp,N));T(close(f)==0);
  }else{
   T(directseq(0)==0);T(holes(0)==0);mixed=1;T(readcomp(M"new.odex",2)==0);
  }
 }
 T(umount("/mnt")==0);sync();printf("PASS cross-boot stage %d\n",stage);return 0;
}
