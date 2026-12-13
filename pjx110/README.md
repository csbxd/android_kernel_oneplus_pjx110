# PJX110 内核源码与 Git 记录

## 基线

以 Google 公布的原始提交记录 GKI，版本对照保存在 [revisions.json](revisions.json)。Google 提交来自 [Android Common Kernel](https://android.googlesource.com/kernel/common/)。GitHub fork 保留这些提交的原始父链。

| Google 分支 | 精确提交 | 上游版本 |
|---|---|---|
| `gki/android14-6.1-2025-07_r9` | [`2403eaeca101`](https://android.googlesource.com/kernel/common/+/2403eaeca1017ed826b2c07594f3bb9b4bb695fb) | 6.1.141 |
| `gki/android14-6.1-2025-12_r24` | [`0baf70f2581d`](https://android.googlesource.com/kernel/common/+/0baf70f2581d2bef029fb08cb61255e420858d10) | 6.1.157 |
| `gki/android14-6.1-lts-6.1.194` | [`56ad3316d796`](https://android.googlesource.com/kernel/common/+/56ad3316d796018d71ae69bde83a51b3cce4c61e) | 6.1.194 |

| OKI 分支 | 本仓库提交 | 对应来源 |
|---|---|---|
| `oki/pjx110-1001-6.1.141` | [`eb9fdcb6a6eb`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/eb9fdcb6a6eb0094fc1b613c07cc70a0bb5c33e3) | [`5c8c927af4bd`](https://github.com/OnePlusOSS/android_kernel_common_oneplus_sm8650/commit/5c8c927af4bd98f35e4d0bfd5a2d1fdba30f3b56)，一加 Ace 3 Pro 1001 |
| `oki/oneplus13r-600-6.1.157` | [`473d1461cbc1`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/473d1461cbc18557499eaeb89ed25703aa07be13) | [`7a7ae28e849b`](https://github.com/OnePlusOSS/android_kernel_common_oneplus_sm8650/commit/7a7ae28e849b0f9b42b8b6fc26feebe1864bf7ac)，一加 13R 600 |
| `oki/pjx110-1301-b6` | [`112014907a00`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/112014907a005ba1ac86c20b0240caf5568754f6) | 1301 对照源码，仅作历史回归 |
| `oki/pjx110-1301-b7` | [`03ba5ccfe3e2`](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/03ba5ccfe3e2b48a74de5e4fe6ebdd462cd5459d) | 1301 当前维护版 |

在 6.1.194 上先形成 [平台适配提交](https://github.com/csbxd/android_kernel_oneplus_pjx110/commit/673f54acf90bbac8a0251dc916dcde08c84a85c2)，再分别生成两条兄弟提交。这样可分别检查 GKI 到 OKI 的全量差异，或只看两种 F2FS 实现。平台提交只用于拆分差异。比较 6、7 两版时使用 `git diff` 的双端点形式，三点比较会从共同祖先开始。

```text
Google 6.1.141  2403eaeca101 ── PJX110 1001  eb9fdcb6a6eb
Google 6.1.157  0baf70f2581d ── 13R 600      473d1461cbc1
Google 6.1.194  56ad3316d796 ── SM8650      673f54acf90b
                                        ├── #6 112014907a00
                                        └── #7 03ba5ccfe3e2 ── main（工具、厂商源、文档）
```

厂商源码来自 [OnePlusOSS SM8650 modules and devicetree](https://github.com/OnePlusOSS/android_kernel_modules_and_devicetree_oneplus_sm8650/commit/a7ab73a78d71452a1f3bd4c04e2f8aa9ea4ea014) 中构建所需的目录，带有适配后的 `sa_common_struct.h`。导出的 vendor 子树含 518 个文件。HMBIRD 调度适配参考 [公开的反向变更](https://github.com/ferstar/realme_GT5pro-AndroidV-common-source/commit/802d968fb2c726f0a9dd88fed80a003d724769d4)。公开 13R 的同版差异以及 PJX110 的平台目录共同构成移植依据，一加未发布的 1301 完整源码不在本仓库内。

## 查看和核对

保留 Git 历史的维护者可直接执行以下命令。只有最新分支的浅克隆可先取回项目所需的七个标签，深度 3 足够检查 OKI 父提交。

```bash
git fetch --depth=3 --no-tags origin 'refs/tags/gki-6.1.*:refs/tags/gki-6.1.*' 'refs/tags/oki-*:refs/tags/oki-*'
python3 pjx110/prepare.py --verify-refs --check
git diff --stat gki-6.1.157-android14 oki-oneplus13r-600-6.1.157
git diff --stat gki-6.1.194-android14 oki-pjx110-1301-6.1.194-b7
git diff oki-pjx110-1301-6.1.194-b6 oki-pjx110-1301-6.1.194-b7 -- fs/f2fs fs/iomap/direct-io.c include
git log --format=fuller -2 oki-pjx110-1301-6.1.194-b7
```

`--verify-refs` 校验各条记录中的提交对象、父子关系及 Git 树。仅需编译最新版本时无需上述取回标签操作。`--check` 核对第 7 版的 common 和 vendor 树。带输出参数时，脚本会生成 `input.json` 并校验 39 个 F2FS 和相关接口文件。

## 构建

在仓库根目录执行。需要 Linux x86_64、Python 3.9 或更高版本、Git、tar、GNU make、GCC/G++、bc、flex、bison、OpenSSL 和内核常用编译依赖。TC 指向 Android 的 prebuilts，需包含 `clang/host/linux-x86/clang-r487747c/bin/clang` 及 `kernel-build-tools/linux-x86/bin/pahole`。

```bash
export TC=/path/to/kernel_platform/prebuilts
JOBS=24 bash pjx110/build.sh ../build-pjx110
```

输入是已提交的 Git 版本，默认 HEAD，第二个位置参数可传入已取回的 OKI 标签。维护文件放在 `pjx110/` 与 `.github/`，导出源码时从 common 树排除这两个目录。请在仓库外选择尚不存在的输出目录。源码中的厂商链接依据原布局解析，直接在克隆根目录执行 make 缺少对应的上级 vendor 路径。

输出包含 `out/arch/arm64/boot/Image`、`out/vmlinux.symvers`、`out/.config`、`config.diff` 和校验清单。构建命令检查 20 个 DS 配置项及 8,483 个原厂符号的 CRC。配置中的符号白名单路径在构建时重写为本次输出路径。证书是验证原厂模块所需的公开 X.509 证书。构建时间、签名材料与路径可能导致新的二进制哈希不同。

## 两次参考构建

| 构建 | common Git 树 | 原始 Image SHA-256 | 原始 boot SHA-256 |
|---|---|---|---|
| 6 | `8fb787aa01cae74a15f6b12b7fb34f2c69d82e12` | `5ca914f60269749cffa63f1fd0d0efb7671fa5955f9c1e7e6e654792b77c3d9d` | `e127e7a759be28422cad69eef3d2f8e116c107ba879686438828aab71d23ee0f` |
| 7 | `2f3390bd221b31ac025d2a959ba616a81ccfaf42` | `cea89338d6e68cae2ef2caf649f21843abc3bbea52844718b57cb72d2fc132d2` | `88d560fce475c0f93d65c9995503ccfe1f56a2263f74e21fbb92af839b785858` |

## 测试和维护

[F2FS 审查记录](review/F2FS.md) 列出 32 处冲突的处理。另可查看 [磁盘布局](review/disk-layout.tsv) 和 [私有字段差异](review/private-layout.tsv)。`f2fs_inode_info` 和 `f2fs_sb_info` 布局随新版 Google 代码发生变化，引用私有头文件的一加组件已经随内核重编。

在支持 KVM 的 AArch64 主机上安装静态 GCC、make_f2fs、cpio、gzip 和 qemu-system-aarch64。以下示例使用自行构建的两个 ARM64 Image，所有路径使用绝对路径。测试以稀疏文件和客体内存盘运行。没有 KVM 时去掉 `KVM=1` 即可使用 TCG。请勿直接在手机上执行测试 init。

```bash
cd pjx110/tests
bash mkdisk.sh
bash pack.sh
KVM=1 bash matrix.sh /absolute/path/to/build7/Image /absolute/path/to/build6/Image /absolute/path/to/new-result-directory
```

已验证的版本标签保持固定。后续更换基线时，为新 GKI 提交建立独立分支，记录对应厂商版本和树，提交平台差异、F2FS 适配、测试和版本清单。每个新版本增加标签，保留已有对照记录。
