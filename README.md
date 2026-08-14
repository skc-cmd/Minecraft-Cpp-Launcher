# Minecraft C++ Launcher

---

一个基于 C++ 开发的 Minecraft 客户端启动器，支持游戏安装、启动、模组管理、用户管理等功能。

GitHub: https://github.com/skc-cmd/Minecraft-Cpp-Launcher  
License: GPL v3

### 简介

Minecraft C++ Launcher 是一款专为 Windows 平台设计的轻量级 Minecraft 客户端启动器。它简化了官方客户端的下载、配置和启动流程，支持 **离线账号** 管理、**Modrinth** 模组下载和 **options.txt** 可视化配置。

### 功能特性

- **安装游戏**：自动从 Mojang 官方源获取并下载指定版本的客户端 (`client.jar`)、依赖库 (`libraries`) 和资源文件 (`assets`)。
- **启动游戏**：根据您配置的内存、JVM 参数和优化选项，一键启动游戏。
- **删除游戏**：快速移除不再需要的游戏版本及其所有文件。
- **用户管理**：
    - **离线账号**：支持创建多个离线用户，自动生成 UUID。
    - **切换用户**：游戏启动时使用当前选中用户的名称和 UUID。
    - **数据持久化**：用户信息保存在 `user.json` 中。
- **修改版本配置 (`options.txt`)**：提供交互式界面，方便地修改游戏的视频、音频、控制等设置。
- **启动选项配置**：为每个游戏版本单独设置最小/最大内存、启用优化参数等。
- **模组管理**：
    - **安装 MOD**：通过文件选择对话框，便捷地将 `.jar` 模组文件复制到 `mods` 文件夹。
    - **从 Modrinth 安装 MOD**：搜索并直接从 Modrinth 平台下载模组。
    - **查看已安装模组**：列出 `mods` 文件夹中的所有模组，并支持删除。
- **安装启动器**：将启动器复制到程序根目录，方便备份或分发。
- **用户反馈系统**：内置反馈功能，您可以将意见和建议直接发送给开发者（需配置 `feedback.txt`）。
- **版本列表**：查看可用的 Minecraft 正式版本。

### 环境要求

- **操作系统**：Windows 7 或更高版本。
- **Java 环境**：需要安装 Java 运行时环境 (JRE) 或 Java 开发工具包 (JDK) **17 或更高版本**。
    - 推荐下载：Java 21 (LTS) 或 Java 26。

### 下载与运行

1.  从 [Releases](https://github.com/skc-cmd/Minecraft-Cpp-Launcher/releases) 页面下载最新版本的 `MinecraftCppLauncher.exe`。
2.  将下载的 `.exe` 文件放在您希望作为游戏根目录的文件夹中（例如 `D:\Minecraft`）。
3.  双击运行 `MinecraftCppLauncher.exe`。

### 首次使用流程

1.  **注册账号**：首次启动会进入注册界面，输入用户名创建离线账号。
2.  **检测 Java**：程序会自动检测系统中的 Java 版本。如果未找到，请根据提示安装 Java。
3.  **开始使用**：您将看到主菜单，可以开始安装或管理您的游戏了。

### 使用指南

#### 主菜单

程序启动后，您会看到如下主菜单：

```
========================================
  Minecraft C++ Launcher
========================================
当前用户: Player
========================================
  1. 安装游戏
  2. 启动游戏
  3. 删除游戏
  4. 修改版本配置 (options.txt)
  5. 配置启动选项 (Java参数)
  6. 安装启动器
  7. 安装MOD (复制文件到mods文件夹)
  8. 从Modrinth安装MOD
  9. 查看已安装的模组
  10. 查看已安装的游戏
  11. 发送反馈
  12. 关于
  13. 切换用户
  0. 退出
========================================
请选择操作:
```

#### 核心功能详解

**1. 安装游戏**
选择 `1`，输入想安装的版本号（如 `1.20.1`）。程序会自动下载客户端、依赖库和资源文件。

**2. 启动游戏**
选择 `2`，从列表中选择一个已安装的版本。程序会使用当前用户启动游戏。

**3. 删除游戏**
选择 `3`，选择要删除的游戏版本。程序会删除对应的版本目录。

**4. 修改版本配置 (options.txt)**
选择 `4`，可视化修改游戏配置文件。

**5. 配置启动选项**
选择 `5`，为特定游戏版本设置内存和 JVM 参数。

**6. 安装启动器**
选择 `6`，将当前启动器复制到程序根目录。

**7. 安装 MOD**
选择 `7`，弹出文件选择窗口，选择本地的 `.jar` 模组文件，复制到 `mods` 目录。

**8. 从 Modrinth 安装 MOD**
选择 `8`，搜索 Modrinth 平台，选择模组和版本，自动下载到 `mods` 目录。

**9. 查看已安装的模组**
选择 `9`，列出 `mods` 目录中的所有模组，并支持删除。

**10. 查看已安装的游戏**
选择 `10`，列出所有已安装的游戏版本及其配置信息。

**11. 发送反馈**
选择 `11`，输入多行反馈内容，通过 UDP 发送至配置的反馈服务器。

**12. 关于**
选择 `12`，查看程序信息。

**13. 切换用户**
选择 `13`，列出所有已注册用户，选择切换当前用户。

### 目录结构

```
MinecraftCppLauncher.exe
minecraft/
├── versions/
│   └── 1.20.1/
│       ├── client.jar
│       ├── launch.bat
│       └── natives/
├── libraries/
│   └── (所有依赖库)
├── assets/
│   ├── indexes/
│   └── objects/
├── options.txt
mods/
├── (模组jar文件)
user.json
launcher_config.txt
feedback.txt
```

### 用户数据格式 (user.json)

```json
{
  "users": [
    {
      "name": "Player",
      "uuid": "00000000-0000-0000-0000-000000000000",
      "type": "offline"
    },
    {
      "name": "User1",
      "uuid": "11111111-1111-1111-1111-111111111111",
      "type": "offline"
    }
  ],
  "current": "Player"
}
```

### 许可证

本项目使用 **GNU General Public License v3.0** 开源许可证。详情请见 [LICENSE](https://github.com/skc-cmd/Minecraft-Cpp-Launcher/blob/main/LICENSE) 文件。

### 第三方依赖

- [nlohmann/json](https://github.com/nlohmann/json)：用于 JSON 解析。
- Windows SDK：WinINet、Shlwapi、WS2_32。

### 开发辅助

本项目的部分代码在开发过程中使用了 **DeepSeek** 辅助编写。

### 联系方式

- **作者**：skc
- **GitHub**：[skc-cmd](https://github.com/skc-cmd)
- **CSDN**：[skc的博客](https://blog.csdn.net/weixin_42156143)
- **项目地址**：[https://github.com/skc-cmd/Minecraft-Cpp-Launcher](https://github.com/skc-cmd/Minecraft-Cpp-Launcher)

如有问题或建议，欢迎在 GitHub 仓库提交 [Issue](https://github.com/skc-cmd/Minecraft-Cpp-Launcher/issues) 或 Pull Request。

---


A C++ based Minecraft client launcher that supports game installation, launching, mod management, and user management.

GitHub: https://github.com/skc-cmd/Minecraft-Cpp-Launcher  
License: GPL v3

### Introduction

Minecraft C++ Launcher is a lightweight Minecraft client launcher designed for the Windows platform. It simplifies downloading, configuring, and starting the official Minecraft client, with support for **offline account** management, **Modrinth** mod downloads, and **options.txt** visual configuration.

### Features

- **Install Game**: Automatically download the client (`client.jar`), libraries (`libraries`), and assets (`assets`) for a specified version from Mojang's official source.
- **Launch Game**: Start the game with one click using your configured memory, JVM arguments, and optimization options.
- **Delete Game**: Quickly remove a game version and all its files.
- **User Management**:
    - **Offline Accounts**: Create multiple offline users with auto-generated UUIDs.
    - **Switch Users**: Use the current user's name and UUID when launching the game.
    - **Data Persistence**: User information is stored in `user.json`.
- **Modify Version Configuration (`options.txt`)**: Interactive interface for modifying video, audio, and control settings.
- **Startup Options Configuration**: Set minimum/maximum memory and enable optimization flags for each game version.
- **Mod Management**:
    - **Install MOD**: Select `.jar` mod files via file dialog and copy them to the `mods` folder.
    - **Install from Modrinth**: Search and download mods directly from the Modrinth platform.
    - **View Installed Mods**: List all mods in the `mods` folder with delete support.
- **Install Launcher**: Copy the launcher to the program root directory for backup or distribution.
- **User Feedback System**: Built-in feedback function to send suggestions to the developer (requires `feedback.txt` configuration).
- **Version List**: View available official Minecraft releases.

### System Requirements

- **Operating System**: Windows 7 or higher.
- **Java Environment**: Java Runtime Environment (JRE) or Java Development Kit (JDK) **17 or higher** is required.
    - Recommended Downloads: Java 21 (LTS) or Java 26.

### Download and Run

1.  Download the latest `MinecraftCppLauncher.exe` from the [Releases](https://github.com/skc-cmd/Minecraft-Cpp-Launcher/releases) page.
2.  Place the `.exe` file in the folder you want as the game root directory (e.g., `D:\Minecraft`).
3.  Double-click `MinecraftCppLauncher.exe` to run it.

### First-Time Setup

1.  **Register Account**: The first launch will show a registration screen. Enter a username to create an offline account.
2.  **Java Detection**: The program will automatically detect the Java version on your system. If not found, please install Java following the prompts.
3.  **Start Using**: You will see the main menu and can begin installing or managing your game.

### User Guide

#### Main Menu

After starting the program, you will see the following main menu:

```
========================================
  Minecraft C++ Launcher
========================================
Current User: Player
========================================
  1. Install Game
  2. Launch Game
  3. Delete Game
  4. Modify Version Configuration (options.txt)
  5. Configure Startup Options (Java Arguments)
  6. Install Launcher
  7. Install MOD (Copy file to mods folder)
  8. Install MOD from Modrinth
  9. View Installed Mods
  10. View Installed Games
  11. Send Feedback
  12. About
  13. Switch User
  0. Exit
========================================
Please select an option:
```

#### Core Features

**1. Install Game**
Select `1` and enter the version number (e.g., `1.20.1`). The program will automatically download the client, libraries, and assets.

**2. Launch Game**
Select `2` and choose an installed version. The program will launch the game using the current user.

**3. Delete Game**
Select `3` and choose the game version to delete. The program will remove the corresponding version directory.

**4. Modify Version Configuration (options.txt)**
Select `4` to visually modify the game configuration file.

**5. Configure Startup Options**
Select `5` to set memory and JVM arguments for a specific game version.

**6. Install Launcher**
Select `6` to copy the current launcher to the program root directory.

**7. Install MOD**
Select `7` to open a file dialog, choose a local `.jar` mod file, and copy it to the `mods` directory.

**8. Install from Modrinth**
Select `8` to search the Modrinth platform, select a mod and version, and download it to the `mods` directory.

**9. View Installed Mods**
Select `9` to list all mods in the `mods` directory with delete support.

**10. View Installed Games**
Select `10` to list all installed game versions and their configuration.

**11. Send Feedback**
Select `11` to enter multi-line feedback, sent via UDP to the configured feedback server.

**12. About**
Select `12` to view program information.

**13. Switch User**
Select `13` to list all registered users and switch the current user.

### Directory Structure

```
MinecraftCppLauncher.exe
minecraft/
├── versions/
│   └── 1.20.1/
│       ├── client.jar
│       ├── launch.bat
│       └── natives/
├── libraries/
│   └── (all dependency libraries)
├── assets/
│   ├── indexes/
│   └── objects/
├── options.txt
mods/
├── (mod jar files)
user.json
launcher_config.txt
feedback.txt
```

### User Data Format (user.json)

```json
{
  "users": [
    {
      "name": "Player",
      "uuid": "00000000-0000-0000-0000-000000000000",
      "type": "offline"
    },
    {
      "name": "User1",
      "uuid": "11111111-1111-1111-1111-111111111111",
      "type": "offline"
    }
  ],
  "current": "Player"
}
```

### License

This project is licensed under the **GNU General Public License v3.0**. See the [LICENSE](https://github.com/skc-cmd/Minecraft-Cpp-Launcher/blob/main/LICENSE) file for details.

### Third-Party Dependencies

- [nlohmann/json](https://github.com/nlohmann/json): For JSON parsing.
- Windows SDK: WinINet, Shlwapi, WS2_32.

### Development Assistance

Portions of this project's code were developed with the assistance of **DeepSeek**.

### Contact

- **Author**: skc
- **GitHub**: [skc-cmd](https://github.com/skc-cmd)
- **CSDN**: [skc's Blog](https://blog.csdn.net/weixin_42156143)
- **Repository**: [https://github.com/skc-cmd/Minecraft-Cpp-Launcher](https://github.com/skc-cmd/Minecraft-Cpp-Launcher)

If you encounter any issues or have suggestions, please submit an [Issue](https://github.com/skc-cmd/Minecraft-Cpp-Launcher/issues) or Pull Request on the GitHub repository.
```
