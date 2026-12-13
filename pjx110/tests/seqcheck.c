#define _GNU_SOURCE
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <errno.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#define TEST(c) do{if (!(c)){printf("FAIL line %d: %s (%s)\n",__LINE__,#c,strerror(errno));return 1;}}while(0)
static uint8_t data[65536],got[65536];
static void fill(int tag){ for (int j=0;j<65536;j++)data[j]=(j*13+(tag+1)*37)%251; }
int seqtest(const char *file) {
 int fd=open(file,O_RDWR|O_CREAT|O_EXCL,0600);TEST(fd>=0);
 int szs[]={3,3,3,32768,32763,32767,32768,32755,1,8192,65536,65536,1025,199,723};
 off_t off=0;
 for (int i=0;i<160;i++){
  int n=szs[i%15];fill(i);
  TEST(write(fd,data,n)==n);off+=n;TEST(lseek(fd,0,SEEK_CUR)==off);
 }
 TEST(fsync(fd)==0);TEST(close(fd)==0);
 fd=open(file,O_RDONLY);TEST(fd>=0);
 struct stat st;TEST(fstat(fd,&st)==0);TEST(st.st_size==off);
 for (int i=0;i<160;i++){int n=szs[i%15];fill(i);TEST(read(fd,got,n)==n);TEST(memcmp(got,data,n)==0);}
 TEST(close(fd)==0);TEST(unlink(file)==0);
 printf("PASS 160 sequential writes, position, fsync, reopen, read and compare, bytes=%ld\n",(long)off);return 0;
}
static int fs_test(void) {
 int image=open("/disk",O_RDONLY);TEST(image>=0);int dev=open("/dev/ram0",O_WRONLY);TEST(dev>=0);
 int n;while((n=read(image,data,sizeof(data)))>0) TEST(write(dev,data,n)==n);TEST(n==0);
 TEST(close(dev)==0);close(image);
 TEST(mount("/dev/ram0","/mnt","f2fs",0,"background_gc=off")==0);
 int st=seqtest("/mnt/file");TEST(umount("/mnt")==0);return st;
}
int main(int argc,char**argv){
 if(getpid()!=1){if(argc!=2)return 2;return seqtest(argv[1]);}
 mount("devtmpfs","/dev","devtmpfs",0,0);int fd=open("/dev/console",O_RDWR);
 for(int j=0;j<3;j++)dup2(fd,j);
 mount("proc","/proc","proc",0,0);mount("sysfs","/sys","sysfs",0,0);
 int s=fs_test();printf("F2FS result %d\n",s);fflush(stdout);reboot(RB_POWER_OFF);return 0;
}
