#define _GNU_SOURCE
#define main legacy_main
#include "seqcheck.c"
#undef main
#include <linux/fscrypt.h>
#include <linux/fsverity.h>
#include <linux/fs.h>
#include <sys/ioctl.h>
#include <sys/xattr.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/sysmacros.h>
#include <dirent.h>
#include <sched.h>
#define __user
#include "f2fs.h"
#define T(cond) do {if(!(cond)){printf("FAIL %s:%d %s errno=%d (%s)\n", __func__,__LINE__,#cond,errno,strerror(errno));return 1;}}while(0)
#define M "/mnt/"
#define DEV "/dev/ram0"
#define SYS "/sys/fs/f2fs/ram0/"
#define N (1024*1024)
static unsigned char src[N] __attribute__((aligned(4096))), tmp[N] __attribute__((aligned(4096)));
static int initdisk(int vendor) {
 int fd=open("/disk",O_RDONLY),out=open(DEV,O_RDWR);
 uint64_t off,sz;
 T(fd>=0&&out>=0);T(ioctl(out,BLKGETSIZE64,&sz)==0 && sz==(36ULL<<30));
 int n;while((n=read(fd,&off,8))==8){
  T(off<sz&&read(fd,tmp,4096)==4096);
  if(off<8192){
   uint32_t *flags=(void*)(tmp+1024+2180);T((*flags&0x2009)==0x2009);
   if(vendor)*flags|=0xa0000000u;
  }
  T(pwrite(out,tmp,4096,off)==4096);
 }
 T(n==0 && fsync(out)==0);close(out);close(fd);return 0;
}
static int sysval(const char *path,const char *v) {
 int f=open(path,O_WRONLY);if(f<0)printf("%s ",path);T(f>=0);T(write(f,v,strlen(v))==(int)strlen(v));close(f);return 0;
}
static int readval(const char *path) {
 char b[512]={0};int f=open(path,O_RDONLY);T(f>=0);T(read(f,b,sizeof(b)-1)>0);close(f);printf("%s: %s\n",path,b);return 0;
}
static int mixed, fixed;
static int comp_bytes=N;
static void pattern(int seed) {
 if(mixed && seed>=2 && seed<=8){
  uint32_t x=0xbadc0ffe;
  for(int i=0;i<N;i++){x=x*1664525u+1013904223u;
   src[i]=i%4096 < (i/4096%7==0 ? 4096:1307)?(x>>24):(unsigned char)(i/4096);
  }
  return;
 }
 for(size_t i=0;i<N;i++)src[i]=(i%4096<3584)? ((i/4096+seed)%127) : ((i*173+i/37+seed)%251);
}
static int basic(int ack194) {
 T(seqtest(M"seq")==0);
 int fd=open(M"write",O_RDWR|O_CREAT|O_EXCL,0600);T(fd>=0);
 pattern(10);T(write(fd,src,N)==N);T(fsync(fd)==0);
 T(fsetxattr(fd,"user.test","abc",3,0)==0);
 T(fallocate(fd,FALLOC_FL_PUNCH_HOLE|FALLOC_FL_KEEP_SIZE,8192,4096)==0);
 memset(src+8192,0,4096);T(pwrite(fd,"hello",5,131072)==5);memcpy(src+131072,"hello",5);
 T(lseek(fd,0,SEEK_CUR)==N);
 void *p=mmap(NULL,N,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);T(p!=MAP_FAILED);
 memset((char*)p+262144,'k',4096);memset(src+262144,'k',4096);T(msync(p,N,MS_SYNC)==0);T(munmap(p,N)==0);
 T(fsync(fd)==0);T(close(fd)==0);T(rename(M"write",M"published")==0);
 fd=open(M"published",O_RDONLY|O_DIRECT);T(fd>=0);T(read(fd,tmp,N)==N);T(memcmp(src,tmp,N)==0);T(close(fd)==0);
 fd=open(M"published",O_RDWR);T(fd>=0);T(fgetxattr(fd,"user.test",got,20)==3);T(!memcmp(got,"abc",3));
 T(ioctl(fd,F2FS_IOC_START_ATOMIC_WRITE)==0);
 T(pwrite(fd,"BAD",3,0)==3);
 if(ack194){errno=0;T(fallocate(fd,FALLOC_FL_PUNCH_HOLE|FALLOC_FL_KEEP_SIZE,0,4096)<0 && errno==EOPNOTSUPP);puts("PASS atomic punch rejected");}
 T(ioctl(fd,F2FS_IOC_ABORT_ATOMIC_WRITE)==0);T(pread(fd,tmp,N,0)==N);T(!memcmp(src,tmp,N));
 T(ioctl(fd,F2FS_IOC_START_ATOMIC_WRITE)==0);T(pwrite(fd,"yes",3,0)==3);T(ioctl(fd,F2FS_IOC_COMMIT_ATOMIC_WRITE)==0);memcpy(src,"yes",3);
 T(ioctl(fd,F2FS_IOC_WRITE_CHECKPOINT)==0);T(pread(fd,tmp,N,0)==N);T(!memcmp(src,tmp,N));close(fd);
 puts("PASS pwrite, mmap, xattrs, holes, rename, direct read, atomic abort/commit, checkpoint");
 return 0;
}
static int reread(void) {
 int f=open(M"published",O_RDONLY);T(f>=0);T(read(f,tmp,N)==N);T(!memcmp(src,tmp,N));T(close(f)==0);
 T(unlink(M"published")==0);puts("PASS full unmount and remount");return 0;
}
static int compact(const char *name,int log) {
 int fd=open(name,O_CREAT|O_EXCL|O_RDWR,0600);T(fd>=0);pattern(log);
 struct f2fs_comp_option opt={0};unsigned long flags=0;
 T(ioctl(fd,FS_IOC_GETFLAGS,&flags)==0);
 if(!(flags&FS_COMPR_FL)){flags|=FS_COMPR_FL;T(ioctl(fd,FS_IOC_SETFLAGS,&flags)==0);}
 T(ioctl(fd,F2FS_IOC_GET_COMPRESS_OPTION,&opt)==0);
 printf("compression test %s algo=%u log=%u\n",name,opt.algorithm,opt.log_cluster_size);
 T(opt.log_cluster_size==log);
 struct f2fs_comp_option_v2 real={0};
 struct f2fs_extra_attr attr={.field=F2FS_EXTRA_ATTR_COMPR_OPTION,.attr_size=sizeof(real),.attr=(uintptr_t)&real};
 T(ioctl(fd,F2FS_IOC_GET_EXTRA_ATTR,&attr)==0);
 T(real.log_cluster_size==log&&real.algorithm==1&&((real.flag>>1)&3)==fixed);
 printf("PASS v2 extra attributes layout=%d cluster_pages=%d\n",fixed,1<<log);
 T(write(fd,src,comp_bytes)==comp_bytes);T(fsync(fd)==0);
 T(ioctl(fd,F2FS_IOC_COMPRESS_FILE)==0);T(fsync(fd)==0);
 unsigned long long cnt=0;T(ioctl(fd,F2FS_IOC_GET_COMPRESS_BLOCKS,&cnt)==0);
 printf("saved blocks %llu\n",cnt);T(cnt>0);
 T(close(fd)==0);return 0;
}
static int readcomp(const char *name,int log) {
 int fd=open(name,O_RDWR);T(fd>=0);pattern(log);
 for(int j=0;j<32;j++){
  int i=(j*47)%(comp_bytes/4096);
  T(!posix_fadvise(fd,0,N,POSIX_FADV_DONTNEED));T(pread(fd,tmp,4096,i*4096)==4096);T(!memcmp(src+i*4096,tmp,4096));
 }
 T(pread(fd,tmp,comp_bytes,0)==comp_bytes);T(!memcmp(src,tmp,comp_bytes));
 T(pwrite(fd,"xy",2,65535)==2);memcpy(src+65535,"xy",2);T(fsync(fd)==0);
 T(ioctl(fd,F2FS_IOC_DECOMPRESS_FILE)==0);T(fsync(fd)==0);
 T(!posix_fadvise(fd,0,N,POSIX_FADV_DONTNEED));T(pread(fd,tmp,comp_bytes,0)==comp_bytes);T(!memcmp(src,tmp,comp_bytes));
 T(close(fd)==0);T(unlink(name)==0);
 printf("PASS compression remount/random read/overwrite/decompression log=%d\n",log);return 0;
}
static int dedup(void) {
 int o=open(M"outer",O_CREAT|O_EXCL|O_RDWR,0600);T(o>=0);
 int t=open("/mnt",O_TMPFILE|O_RDWR,0600);T(t>=0);
 pattern(45);T(write(o,src,N)==N);T(fsync(o)==0);
 struct f2fs_modify_check_info check={.flag=2,.mode=4};
 T(ioctl(o,F2FS_IOC_MODIFY_CHECK,&check)==0);
 struct f2fs_clone_info clone={.src_fd=o,.flags=0x60};
 T(ioctl(t,F2FS_IOC_CLONE_FILE,&clone)==0);
 struct f2fs_dedup_src create={.inner_fd=t};
 T(ioctl(o,F2FS_IOC_DEDUP_CREATE,&create)==0);
 T(fsync(o)==0);T(close(t)==0);
 int peer=open(M"peer",O_CREAT|O_EXCL|O_RDWR,0600);T(peer>=0);
 T(write(peer,src,N)==N);T(fsync(peer)==0);
 struct f2fs_modify_check_info saved={.flag=2,.mode=4};
 T(ioctl(peer,F2FS_IOC_MODIFY_CHECK,&saved)==0);
 struct f2fs_dedup_dst share={.base_fd=o,.tmp_fd=-1};
 T(ioctl(peer,F2FS_IOC_DEDUP_FILE,&share)==0);
 T(fsync(peer)==0);T(close(peer)==0);T(close(o)==0);
 puts("PASS dedup clone and layer");return 0;
}
static int readdup(void){
 int o=open(M"outer",O_RDWR);T(o>=0);pattern(45);
 struct f2fs_dedup_file_info info={0};
 T(ioctl(o,F2FS_IOC_DEDUP_GET_FILE_INFO,&info)==0);
 printf("dedup is_layered=%d is_deduped=%d group=%d\n",info.is_layered,info.is_deduped,info.group);
 T(info.is_layered || info.is_deduped);T(pread(o,tmp,N,0)==N);T(!memcmp(tmp,src,N));
 int second=open(M"outer",O_RDONLY);T(second>=0);T(close(second)==0);
 T(pwrite(o,"New",3,31241)==3);memcpy(src+31241,"New",3);T(fsync(o)==0);
 T(ioctl(o,F2FS_IOC_DEDUP_GET_FILE_INFO,&info)==0);T(!info.is_layered&&!info.is_deduped);
 T(!posix_fadvise(o,0,N,POSIX_FADV_DONTNEED));T(pread(o,tmp,N,0)==N);T(!memcmp(tmp,src,N));close(o);
 T(unlink(M"outer")==0);
 int peer=open(M"peer",O_RDWR);T(peer>=0);pattern(45);
 T(read(peer,tmp,N)==N);T(!memcmp(tmp,src,N));
 struct f2fs_dedup_revoke rv={.revoke_fd=peer};
 T(ioctl(peer,F2FS_IOC_DEDUP_REVOKE,&rv)==0);
 T(fsync(peer)==0);T(!posix_fadvise(peer,0,N,POSIX_FADV_DONTNEED));T(pread(peer,tmp,N,0)==N);T(!memcmp(tmp,src,N));
 T(close(peer)==0);T(unlink(M"peer")==0);
 puts("PASS dedup read/reopen/revoke-on-write, peer isolation and explicit revoke");return 0;
}
static int key(int dir,int first) {
 struct fscrypt_add_key_arg *k=calloc(1,sizeof(*k)+64);
 k->key_spec.type=FSCRYPT_KEY_SPEC_TYPE_IDENTIFIER;k->raw_size=64;
 for(int i=0;i<64;i++)k->raw[i]=i*17+9;
 T(ioctl(dir,FS_IOC_ADD_ENCRYPTION_KEY,k)==0);
 struct fscrypt_policy_v2 pol={.version=FSCRYPT_POLICY_V2,.contents_encryption_mode=FSCRYPT_MODE_AES_256_XTS,.filenames_encryption_mode=FSCRYPT_MODE_AES_256_CTS};
 memcpy(pol.master_key_identifier,k->key_spec.u.identifier,16);
 if(first)T(ioctl(dir,FS_IOC_SET_ENCRYPTION_POLICY,&pol)==0);
 free(k);return 0;
}
#include "cmp.h"
static int cryptfile(int first) {
 if(first)T(mkdir(M"secure",0700)==0);
 int d=open(M"secure",O_DIRECTORY|O_RDONLY);T(d>=0);T(key(d,first)==0);
 int f=openat(d,"seqzone",first?O_CREAT|O_EXCL|O_RDWR:O_RDWR,0600);T(f>=0);
 int seq=0;
 if(first)T(ioctl(f,F2FS_IOC_SET_SEQZONE_FILE,&seq)==0);
 T(ioctl(f,F2FS_IOC_GET_SEQZONE_FILE,&seq)==0&&seq==1);
 pattern(13);
 if(first){
  for(int i=0;i<256;i++){int j=(i*73)%256;T(pwrite(f,src+4096*j,4096,4096*j)==4096);}
  T(fsync(f)==0);
 }
 T(pread(f,tmp,N,0)==N);T(!comparepages(src,tmp,N));close(f);close(d);
 puts(first?"PASS fscrypt v2 and SEQZONE random writes":"PASS encrypted SEQZONE remount/read");return 0;
}
static int boost(void){
 T(sysval(SYS"appboost","1")==0);T(readval(SYS"appboost")==0);
 int fd=open(M"src",O_CREAT|O_RDWR,0600);T(fd>=0);pattern(37);
 T(write(fd,src,N)==N);T(fsync(fd)==0);struct stat st;T(fstat(fd,&st)==0);
 int gen=0;T(ioctl(fd,FS_IOC_GETVERSION,&gen)==0);
 struct {unsigned start,len,index;}ext[2]={{0,4,0},{10,8,0}};
 struct merge_file_user u={.ino=st.st_ino,.extent_count=2,.i_generation=gen,.mtime=st.st_mtim.tv_sec*1000000000ULL+st.st_mtim.tv_nsec,.extents=(void*)ext};
 int t=open("/mnt",O_TMPFILE|O_RDWR,0600);T(t>=0);
 T(ioctl(t,F2FS_IOC_START_MERGE_FILE,&u)==0);
 T(ioctl(t,F2FS_IOC_END_MERGE_FILE)==0);T(fsync(t)==0);
 unsigned long ms=5000;
 T(!posix_fadvise(fd,0,N,POSIX_FADV_DONTNEED));
 T(ioctl(t,F2FS_IOC_PRELOAD_FILE,&ms)==0);
 T(pread(fd,tmp,N,0)==N);T(!memcmp(src,tmp,N));close(t);close(fd);
 puts("PASS APPBOOST merge and preload");return 0;
}
#include "extra.h"
#include "dio.h"
#include "cross.h"
static int volume(int vendor,const char *layout,int log) {
 char opts[240];snprintf(opts,sizeof(opts),"background_gc=off,inlinecrypt,compress_layout=%s,compress_algorithm=lz4,compress_log_size=%d,compress_mode=user",layout,log);
 printf("CASE vendor=%d opts=%s\n",vendor,opts);
 T(initdisk(vendor)==0);
 T(mount(DEV,"/mnt","f2fs",0,opts)==0);T(readval(SYS"features")==0);
 T(sysval("/sys/fs/f2fs/features/may_compress","1")==0);
 T(sysval("/sys/fs/f2fs/features/may_set_compr_fl","1")==0);
 T(basic(1)==0);T(umount("/mnt")==0);T(mount(DEV,"/mnt","f2fs",0,opts)==0);T(reread()==0);
 int fails=0;
 if(log==2)fails+=concurrent();
 if(vendor){fails+=boost();fails+=dedup();fails+=cryptfile(1);}
 fails+=compact(M"file.odex",log);
 T(umount("/mnt")==0);T(mount(DEV,"/mnt","f2fs",0,opts)==0);
 if(vendor){fails+=readdup();fails+=cryptfile(0);}
 fails+=readcomp(M"file.odex",log);
 T(umount("/mnt")==0);T(fails==0);return 0;
}
int main(void){
 if(getpid()!=1)return 2;
 mount("devtmpfs","/dev","devtmpfs",0,0);int fd=open("/dev/console",O_RDWR);for(int j=0;j<3;j++)dup2(fd,j);
 setbuf(stdout,NULL);mount("proc","/proc","proc",0,0);mount("sysfs","/sys","sysfs",0,0);
 char cmd[2048]={0};int fp=open("/proc/cmdline",O_RDONLY);int n=read(fp,cmd,sizeof(cmd)-1);close(fp);
 int vendor=!strstr(cmd,"plain=1");int log=2;char *p=strstr(cmd,"clog=");if(p)log=atoi(p+5);
 printf("PJX F2FS test start cmdline=%d\n",n);
 if(strstr(cmd,"partial=1"))comp_bytes-=371;
 mixed=strstr(cmd,"mixed=1")!=NULL;fixed=strstr(cmd,"input=1")==NULL;
 char *stage=strstr(cmd,"cross=");
 int r=stage?cross(atoi(stage+6)):strstr(cmd,"small=1")?smallvol():volume(vendor,fixed?"fixed-output":"fixed-input",log);
 printf("SUITE RESULT %d\n",r);reboot(RB_POWER_OFF);return 0;
}
