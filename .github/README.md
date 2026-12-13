# OnePlus Ace 3 Pro · PJX110 · OKI DS

**当前维护版为 6.1.194-android14-11-o-ds-f194，build 7**。目标为 SM8650、PJX110_16.0.5.1301(CN01)，Android 14 KMI 11。采用 Google ACK 6.1.194 源码，在一加平台适配上重新移植 F2FS。该版本为社区适配，独立于厂商发布的 1301 二进制内核。

## GKI 基线和 OKI 提交

| 对应版本 | Google 原始提交 | 一加参考或本仓库 OKI | 源码比较 |
|---|---|---|---|
| PJX110 1001 · 6.1.141 | [`2403eaeca101`](https://android.googlesource.com/kernel/common/+/2403eaeca1017ed826b2c07594f3bb9b4bb695fb) · `2025-07_r9` | [`eb9fdcb6a6eb`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/eb9fdcb6a6eb0094fc1b613c07cc70a0bb5c33e3) · [一加原始提交](https://github.com/OnePlusOSS/android_kernel_common_oneplus_sm8650/commit/5c8c927af4bd98f35e4d0bfd5a2d1fdba30f3b56) | [查看差异](https://github.com/csbxd/android_kernel_oneplus_pjx110/compare/2403eaeca1017ed826b2c07594f3bb9b4bb695fb..eb9fdcb6a6eb0094fc1b613c07cc70a0bb5c33e3) |
| 13R 600 · 6.1.157 | [`0baf70f2581d`](https://android.googlesource.com/kernel/common/+/0baf70f2581d2bef029fb08cb61255e420858d10) · `2025-12_r24` | [`473d1461cbc1`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/473d1461cbc18557499eaeb89ed25703aa07be13) · [一加原始提交](https://github.com/OnePlusOSS/android_kernel_common_oneplus_sm8650/commit/7a7ae28e849b0f9b42b8b6fc26feebe1864bf7ac) | [查看差异](https://github.com/csbxd/android_kernel_oneplus_pjx110/compare/0baf70f2581d2bef029fb08cb61255e420858d10..473d1461cbc18557499eaeb89ed25703aa07be13) |
| PJX110 1301 · 6.1.194 · #6 | [`56ad3316d796`](https://android.googlesource.com/kernel/common/+/56ad3316d796018d71ae69bde83a51b3cce4c61e) · `android14-6.1-lts` | [`112014907a00`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/112014907a005ba1ac86c20b0240caf5568754f6) · 旧 F2FS 对照 | [查看差异](https://github.com/csbxd/android_kernel_oneplus_pjx110/compare/56ad3316d796018d71ae69bde83a51b3cce4c61e..112014907a005ba1ac86c20b0240caf5568754f6) |
| PJX110 1301 · 6.1.194 · #7 | [`56ad3316d796`](https://android.googlesource.com/kernel/common/+/56ad3316d796018d71ae69bde83a51b3cce4c61e) · `android14-6.1-lts` | [`03ba5ccfe3e2`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/03ba5ccfe3e2b48a74de5e4fe6ebdd462cd5459d) · 重新移植的 F2FS | [查看差异](https://github.com/csbxd/android_kernel_oneplus_pjx110/compare/56ad3316d796018d71ae69bde83a51b3cce4c61e..03ba5ccfe3e2b48a74de5e4fe6ebdd462cd5459d) |

[第 6 版与第 7 版的 25 个文件差异](https://github.com/csbxd/android_kernel_oneplus_pjx110/compare/112014907a005ba1ac86c20b0240caf5568754f6..03ba5ccfe3e2b48a74de5e4fe6ebdd462cd5459d) · [完整 Git 对照与构建说明](https://github.com/csbxd/android_kernel_oneplus_pjx110/blob/main/pjx110/README.md) · [机器可读的版本记录](https://github.com/csbxd/android_kernel_oneplus_pjx110/blob/main/pjx110/revisions.json) · [F2FS 审查](https://github.com/csbxd/android_kernel_oneplus_pjx110/blob/main/pjx110/review/F2FS.md)

Google 分支直接指向原始提交。两条一加参考分支使用相应 GKI 作为本地导入的父提交，保留 OnePlusOSS 原始 Git 树和文件模式。导入提交与厂商原提交的父链不同，原始 SHA 和链接保存在提交说明及版本记录中。13R 提供同平台参考，PJX110 公开的 1001 源码单独留档。

## 快速开始

```bash
git clone --depth=1 --single-branch -b main https://github.com/csbxd/android_kernel_oneplus_pjx110.git
cd android_kernel_oneplus_pjx110
python3 pjx110/prepare.py --check ../pjx110-src
```

导出的 `../pjx110-src/kernel_platform/common` 和 `../pjx110-src/vendor` 采用一加原有的相对目录布局。构建请使用 `main` 中的 `pjx110/build.sh`。原始 `gki/*` 与 `oki/*` 分支专供比较，不包含维护工具。

## 验证范围

第 7 版已通过隔离 F2FS 测试和 PJX110 的临时启动验证。真机验证包括加密 SEQZONE 跨页写入、直接 I/O、去重后独立改写、原子写、fs-verity、629 个运行模块及 Droidspaces 必需项。全局压缩和 AppBoost 的完整功能在虚拟盘上验证。25 个磁盘结构与原厂 BTF 相符，两个 F2FS 私有内存结构的大小有变化。验证记录不能覆盖其他机型、其他固件或长期运行。

**第 6 版仅用于历史对照。** 虚拟盘复测发现它在特定 SEQZONE 零索引文件跨页改写后可能读回不一致。第 7 版修复该路径。切换内核无法自动恢复既有文件中已经被覆盖的数据。

本仓库提供源代码和验证方法，不发布手机备份、私钥或设备镜像。上游内核的贡献说明仍保留在 [原始 README.md](https://github.com/csbxd/android_kernel_oneplus_pjx110/blob/main/README.md)。
