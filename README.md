# DINO BRAWL（PS2 原生版原型）

仿《恐龙快打》玩法的**原创**横版清版动作游戏，目标平台是 PS2 主机（自制程序 ELF）。
不含任何《恐龙快打》原素材、角色或商标；人物、关卡、名称均为原创。

> **当前状态：已通过 GitHub Actions（ps2dev/ps2dev 容器 + PS2SDK 15.2.0）编译成功，产出 `dinobrawl.elf`（1.5 MB，ELF 32-bit LSB MIPS N32，静态链接）。尚未在 PCSX2 或 PS2 真机上运行验证。**
> 编译产物已下载到 `dist/dinobrawl.elf`。本机是 macOS，没有 PS2SDK 与 PCSX2，因此只完成了“编译验证”，游戏实际运行效果未实测。
> 本轮为原创游戏原型（非街机《恐龙快打》移植），无音效。

---

## 一、游戏内容

| 项目 | 内容 |
| --- | --- |
| 类型 | 单人横版清版（Beat 'em up），2.5D 纵深走位 |
| 关卡 | 一关三阶段：琥珀峡谷 → 骨桥 → 暴龙巢穴（首领战） |
| 生命 | 3 条命，每阶段 99 秒倒计时；时间到或血空扣 1 条命 |
| 得分 | 命中、击倒、通关奖励、剩余时间奖励；最高分只存在内存里（退出即清空） |
| 画面 | 纯色块拼出的 low-poly 风格，无贴图、无外部素材 |
| 音效 | **暂无**（第一版先跑通玩法，后续再接 PS2 音频库） |

### 操作（DualShock 2）

| 按键 | 作用 |
| --- | --- |
| 十字键 左/右 | 左右移动、转向 |
| 十字键 上/下 | 前后走位（纵深） |
| ×（CROSS） | 出拳，可打三连击（6 / 8 / 12 伤害） |
| □（SQUARE） | 踢击（14 伤害，击退更远） |
| ○（CIRCLE） | 跳跃 |
| 跳起后按 × | 飞踢（16 伤害） |
| START | 标题界面开始；游戏中暂停 / 继续 |
| SELECT | 暂停界面返回标题 |

### 敌人

| 类型 | 血量（默认） | 特点 |
| --- | --- | --- |
| 小兵（1） | 26 | 数量多，抬手 22 帧后出拳 |
| 壮汉（2） | 64 | 更慢更耐打，伤害 9 |
| 首领·骨暴龙（3） | 200 | 第三阶段登场，体型 1.75 倍，伤害 15，屏幕底部有首领血条 |

---

## 二、三个可调参数

都在 `src/main.c` 顶部，改完重新 `make` 即可：

| 参数 | 默认 | 建议范围 | 作用 |
| --- | --- | --- | --- |
| `KNOB_ENEMY_HP` | 100 | 50 ~ 200 | 敌人血量百分比（100 = 原始血量） |
| `KNOB_PLAYER_ATK` | 100 | 50 ~ 200 | 玩家攻击力百分比 |
| `KNOB_STAGE_TIME` | 99 | 30 ~ 180 | 每阶段时限（秒） |

---

## 三、编译环境准备

PS2 原生程序必须用 PS2SDK 里的 `ee-gcc` 交叉编译，普通电脑的 gcc 编不出来。
下面三种方式任选一种；**本机没有 Docker 的话优先用方式 C（GitHub 云端编译）**。

### 方式 C：GitHub Actions 云端编译（不需要本机装环境）

项目里已带好 `.github/workflows/build.yml`，推到 GitHub 后云端自动编译并给出 ELF 下载。

1. 注册 / 登录 [github.com](https://github.com)，点右上角 `+` → `New repository`，填个名字（例如 `ps2-dino-brawl`），选 `Private` 或 `Public` 都行，点 `Create repository`。
2. 在新仓库页面点 `uploading an existing file`（或 `Add file → Upload files`）。
3. 把 `ps2-dino-brawl` 文件夹里的这些东西拖进上传区：
   - `README.md`
   - `Makefile`
   - `src` 文件夹（里面有 `main.c`）
   - `.github` 文件夹（里面有 `workflows/build.yml`）
     - macOS 访达默认不显示隐藏文件夹，先按 `Command + Shift + .`（句点）让它显示出来。
     - 如果 `.github` 拖不进去，也可以改用网页手动建：`Add file → Create new file`，文件名填 `.github/workflows/build.yml`（输入 `/` 会自动建文件夹），把本机 `ps2-dino-brawl/.github/workflows/build.yml` 的内容整个复制粘贴进去，点 `Commit changes`。
4. 上传完点 `Commit changes`。
5. 点仓库顶部的 `Actions` 标签 → 左侧 `build-ps2-elf` → 等它跑完（黄色转圈变**绿色对勾**，约 1~3 分钟）。
6. 点进绿色那次运行 → 页面下方 `Artifacts` → 下载 `dinobrawl-elf` 压缩包 → 解压得到 `dinobrawl.elf`。
7. 把这个 `dinobrawl.elf` 拷到 FAT32 U 盘根目录，插 PS2 → FMCB 启动 wLaunchELF → 进 `mass:/` 选中它按 ○ 运行。**不需要 ISO。**

如果 Actions 是**红色叉**：点进那次运行 → 点红色步骤 → 把里面 `make` 的报错整段复制回来，我按报错改源码或工作流。

### 方式 A：Docker（推荐）

1. 安装并启动 Docker Desktop。
2. 拉取 PS2 开发镜像：
   ```bash
   docker pull ps2dev/ps2dev:latest
   ```
3. 进入本项目目录（`ps2-dino-brawl`），一条命令完成安装 make 与编译（镜像基于 Alpine，**没有 bash，也没有预装 make**）：
   ```bash
   # macOS / Linux
   docker run --rm -v "$(pwd)":/src -w /src ps2dev/ps2dev:latest sh -c "apk add --no-cache make && make"
   # Windows PowerShell 把 "$(pwd)" 换成 ${PWD}
   ```
   镜像已自带 PS2SDK（`mips64r5900el-ps2-elf-gcc`）与 gsKit（`$PS2DEV/gsKit`，库为 `-lgskit -lgskit_toolkit -ldmakit`），无需另外安装（本项目 Makefile 已按此配置）。
4. 想进容器手动排查时：
   ```bash
   docker run --rm -it -v "$(pwd)":/src -w /src ps2dev/ps2dev:latest sh
   # 容器内：
   apk add --no-cache make
   make
   ```

### 方式 B：Linux / WSL2 原生安装

安装 ps2dev 工具链（PS2SDK + ee-gcc，release 安装包或官方 docker 脚本均可），
确认交叉编译器（`mips64r5900el-ps2-elf-gcc` 或 `ee-gcc`）在 PATH 里、`$PS2SDK` 已设置，系统里有 `make`，并装好 gsKit（头文件 `$PS2DEV/gsKit/include`，库在 `$PS2DEV/gsKit/lib`）。
不同发行版命令略有差异，装完以 `which ee-gcc` 有输出为准。

---

## 四、编译

在容器 / 已配好环境的终端里，进入项目目录：

```bash
make clean
make
```

- 成功：当前目录生成 `dinobrawl.elf`。
- 报 `gsKit.h: No such file or directory`：`gsKit.h` 路径和 Makefile 里的 `EE_INCS` 不一致，改 `EE_INCS` 指向实际 `include` 目录（镜像里是 `$(PS2DEV)/gsKit/include`）。
- 报 `cannot find -lgsKit`：新版 gsKit 库名是 `libgskit.a` / `libgskit_toolkit.a` / `libdmakit.a`，用 `-lgskit -lgskit_toolkit -ldmakit`；旧版是 `-lgsKit`，按实际 `ls $PS2DEV/gsKit/lib` 结果改 `EE_LIBS`。
- 其它报错：把完整报错贴回来。

---

## 五、用 PCSX2 模拟器测试（先别急着上真机）

1. 安装 PCSX2（2.x 版本）并准备一份**合法来源**的 PS2 BIOS（从自己的 PS2 主机导出，或使用模拟器允许的方式获取）。
2. PCSX2 菜单：`系统 → 启动文件`（英文界面 `System → Start File...`），选中 `dinobrawl.elf`；也可以直接把 ELF 拖进 PCSX2 窗口。
3. 在 PCSX2 的控制器设置里，把键盘按键映射到：十字键、×、□、○、START、SELECT。
4. 能进标题画面并开始游戏，就说明镜像和目标机可运行；重点观察：血条、敌人是否正常刷新、三个阶段能否依次推进、首领血条是否出现。

---

## 六、在 PS2 真机上运行

> PS2 不能像普通光盘那样直接“烧录 ELF 就玩”。运行自制 ELF 需要主机具备自制启动方式（常见是 **FMCB 记忆卡** 或已改机）。

1. 准备 FAT32 格式 U 盘，把 `dinobrawl.elf` 复制到 U 盘根目录。
2. PS2 插上 U 盘，用 FMCB 启动 `wLaunchELF`（文件管理器）。
3. 进入 `mass:/`，选中 `dinobrawl.elf` 按 ○ 运行。
4. 若画面黑屏或报错，先用 PCSX2 复核，再检查 ELF 是否是本次 `make` 新生成的。

> 没有 FMCB / 改机的主机无法运行，不要尝试刻盘。

---

## 七、代码结构

```
ps2-dino-brawl/
├── README.md        本说明
├── Makefile         PS2SDK 工程 Makefile
└── src/
    └── main.c       全部游戏代码（约 1100 行，单文件）
```

`main.c` 分区：
1. 可调参数与常量（3 个旋钮、屏幕状态、角色状态、阶段表）
2. 3×5 点阵字库（只画大写英文字母、数字和少量符号）
3. 游戏逻辑（玩家更新、敌人 AI、伤害判定、计时、关卡推进、复活/失败）
4. 渲染（背景、角色色块绘制、HUD、标题/暂停/过关/失败叠加层）
5. 手柄读取与主循环

渲染全部用 `gsKit_prim_sprite` 画色块，没有图片资源、没有内存卡读写，所以不需要准备素材。

---

## 八、已知限制与后续

- 编译已通过（GitHub Actions）：2026-12-18 在 `w402950499/PS2-elf` 上由 `ps2dev/ps2dev:latest` 镜像（mips64r5900el-ps2-elf-gcc 15.2.0）编译链接成功；镜像自带 gsKit v2（库名 `libgskit.a`、`libgskit_toolkit.a`、`libdmakit.a`），且 Alpine 镜像需先 `apk add make`。
- **未运行验证**：尚未在 PCSX2 或 PS2 真机运行，画面、手感、关卡推进可能存在问题；真机黑屏/报错请把现象发回来。
- 暂无声效与 BGM：需要接 audsrv / libsd 播放程序化音效或 WAV/ADPCM。
- 最高分不保存到记忆卡（只在本次运行期间保留）。
- 没有过场动画、没有多角色选择、只有一关三阶段。
- 真机需要 FMCB 或改机，普通未改主机跑不了。
