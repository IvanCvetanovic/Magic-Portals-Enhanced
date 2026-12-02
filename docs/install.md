# How to install

Free, with no ads and no accounts. There is no installer: you unpack a folder and start the game from it. (On an iPhone or iPad you instead need a sideloading tool on a computer and your own Apple ID: see [below](#iphone-and-ipad).)

Pick your device: [Windows PC](#windows-pc), [Android phone or tablet](#android-phone-or-tablet), [Linux PC](#linux-pc), [Mac](#mac) or [iPhone and iPad](#iphone-and-ipad). The Mac and iPhone files are recent, carry no developer's signature, and have never been run on a real Mac or iPhone (see [Platforms](../README.md#platforms)).

| | File | Download |
|---|---|---|
| Windows | `MagicPortals-Windows.zip` | [Download](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-Windows.zip) |
| Android | `MagicPortals-Android.apk` | [Download](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-Android.apk) |
| Linux | `MagicPortals-Linux.tar.gz` | [Download](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-Linux.tar.gz) |
| Mac | `MagicPortals-macOS.zip` | [Download](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-macOS.zip) |
| iPhone and iPad | `MagicPortals-iOS.ipa` | [Download](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-iOS.ipa) |

The release also has a [`SHA256SUMS.txt`](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/SHA256SUMS.txt) with the checksum of each file, and the [Releases page](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases) has the release. Each download holds the whole game. The Windows and Linux archives hold the program, a `content` folder with the levels, pictures and sounds, a `PLAYING.txt` with a shorter version of this help, and the licence and notices; the Android file is the app itself, with the game inside.

The download is **not code-signed** (it has no digital signature from a publisher), so Windows asks you to confirm before it runs it. That is a fact about the file and not a warning about its contents; the checksums let you check that you have the file that was published.

## Windows PC

**You need:** a 64-bit Windows PC and a graphics driver that supports Vulkan (version 1.0 or newer; most PCs from the last eight years or so have 1.2 or newer, and an older version has not been tried; update the driver through Windows Update, or from NVIDIA, AMD or Intel). The program in the download of 2026-11-28 was started on one Windows 11 PC, by a script and with Smart App Control off (while it was on, it refused some of this project's builds); nobody has played it on a PC and no other PC has run it; whether it starts on Windows 10 was not tried.

> **Check this first on Windows 11:** because the download is not code-signed, a PC with **Smart App Control** turned on may refuse to run it, and then there is no *Run anyway* button. To see whether it is on, open **Settings**, **Privacy & security**, **Windows Security**, **App & browser control**, **Smart App Control settings**. If it says *On*, the game will probably not start; turning it off is a choice about your whole PC, so decide for yourself.

**[Download for Windows](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-Windows.zip)**

1. **Keep the download.** If the browser says the file *isn't commonly downloaded*: in Edge, click the **···** next to it, then **Keep**, then **Show more**, then **Keep anyway**. In Chrome, choose **Keep**. Browsers say this about new files that few people have downloaded yet.
2. **Extract the zip.** In your *Downloads* folder, right-click *MagicPortals-Windows*, choose **Extract All**, then **Extract**. Do not play from inside the zip: the game needs all of its files.
3. **Open the new folder**, then the folder inside it. There you will find **MagicPortals** (with file extensions shown it is *MagicPortals.exe*) beside the folders `assets` and `content`. Keep it there: the game finds its files next to itself.
4. **Double-click MagicPortals** to start the game.
5. **If a blue window says “Windows protected your PC”**, click **More info**, then **Run anyway**. Windows shows this because the game is new and not signed.

Have fun!

<details>
<summary>It didn't start?</summary>

- **“VCRUNTIME140.dll”, “MSVCP140.dll” or “VCRUNTIME140_1.dll was not found”, or a procedure entry point that was not found** (Windows' own message, before the game opens): the PC lacks Microsoft's C++ runtime, or has an older one than the game was built with. Install the **latest** *Microsoft Visual C++ Redistributable (x64)* from [Microsoft](https://learn.microsoft.com/cpp/windows/latest-supported-vc-redist), even if you already have one of 2015-2022, then start the game again. The download does not carry it.
- **A message about “MFPlat.DLL”** on a Windows *N* edition: install the *Media Feature Pack* from Windows' optional features (the game decodes its sounds with Windows Media Foundation).
- **“No Vulkan graphics driver was found”**: update the graphics driver. A very old PC may not be able to run the game.
- **The game says its data was not found:** it was started from inside the zip, or `MagicPortals.exe` was moved out of its folder. Extract the whole zip and start the program where it is.
- **Nothing happens, or a Smart App Control message:** see *Check this first on Windows 11* above.
- **Anything else:** read the log, `%TEMP%\magicportals.log`, and [report a problem](#reporting-a-problem) with it.

</details>

<details>
<summary>A box called “Fatal Error” appeared, or the game “deleted itself”, or a level “is not playable yet”?</summary>

**This was reported once, on Windows, and it is not solved: what caused it is not known.** A box titled **Fatal Error**, saying “An unexpected error has occurred. Application files have been unexpectedly modified or removed.”, appeared over a level that kept running; when that level was finished the next one would not open, and the game's files seemed to be gone. What is known, and what is not:

- **The box is not the game's.** The game's own error box is titled “Magic Portals” and begins “Magic Portals stopped because of an error”; it is shown only after the game's window has closed, so it cannot sit over a level that is still running. The words of the “Fatal Error” box are in no program or data file of the Windows download (searched for as bytes, in two text encodings, in the copy of the download of 2026-11-28 that the maker holds, on 2026-12-02; the `PLAYING.txt` of later downloads quotes them, from the report, and is the only file that does). So it did not come from the game's own code; what it did come from is not known, and a search of the download cannot see what else runs on a PC.
- **The game does not delete its own files, as far as its source shows.** That source has no code that removes or renames the program, the `assets` folder or the `content` folder; the game removes only files it made itself (temporary files, the log before the last, and saves it is replacing). This is a reading of the source; nobody watched a running game's file operations.
- **“… is not playable yet: … cannot open”** is the game's own text, in small letters over the screen, when it could not open a file that a level needs, for example “1-13 is not playable yet: *path*\level12.tscn: cannot open”. It fits files that are gone, and also files that something refuses to let the game read. The game reads a level's files when it loads the level, which is why the level you are in can go on while the next one will not open. The path in the text says where the game looked: under its own folder (`content\levels`), or under `%TEMP%\supersonic-magicportals`. Please tell us which.

**What to check, in this order:**

1. **Unpack the whole zip into a normal folder**, such as Documents or Desktop: not from inside the zip's window, not from the window of an archive program such as 7-Zip or WinRAR, and not into a temporary folder. A program can empty a folder it made for itself when its window closes, and a cleaning program can empty a temporary folder or old downloads if you let it (Windows' own *Storage Sense*, under *Settings*, *System*, *Storage*, is one). Neither is shown to have happened here.
2. **Check the download before you allow or restore anything.** Download the zip again from the [Releases page](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases), where the game is published, and in a Command Prompt run `certutil -hashfile "%USERPROFILE%\Downloads\MagicPortals-Windows.zip" SHA256` (use the file's real place if it is not in *Downloads*). The line it prints must be the one for `MagicPortals-Windows.zip` in that release's [`SHA256SUMS.txt`](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/SHA256SUMS.txt). If it is not, you do not have the file published here: a copy from another site, or one packed into an installer or a launcher, is not what this project publishes, and a box of this kind could belong to that wrapper (not known).
3. **Look at what your security software did.** In *Windows Security*, *Virus & threat protection*, *Protection history*: is there an entry about MagicPortals or its folder around the time it happened? Another antivirus, a PC cleaner, a “PC manager”, a game launcher, an overlay or a recorder has its own history or quarantine list. If a file of a download whose checksum matched was removed or blocked, restoring it or allowing the folder is a decision about your own PC's protection, so decide for yourself. These are Windows' own menus and none of this was tried with this game.
4. **See what is left.** Look in the Recycle Bin, and in the game's folder: is `MagicPortals` (`MagicPortals.exe`) still beside the folders `assets` and `content`? If anything is missing, delete that folder and unpack the zip again. Your medals are in `%APPDATA%\Magic Portals`, not in that folder.

**What to send** with a [report](#reporting-a-problem) (the game's files are not to be attached):

- **The two logs, copied before you start the game again.** Paste `%TEMP%` into the address bar of a File Explorer window and press Enter, then copy `magicportals.log` (the last run) and `magicportals.prev.log` (the one before it). Every start moves the last log to `magicportals.prev.log` and replaces the one that was there, so a second start after it happened erases its record. If neither file is in `%TEMP%`, look in `%APPDATA%\Magic Portals\scratch` (where the game writes them if it cannot use the temporary folder), and say that neither exists if so: a cleaner may have taken them too. The lines that matter start with `folders:` (where the game looked for its files) or contain `refused:` or `cannot open`.
- **A photograph of the whole screen with the box on it** and, if it appears again, which program owns it: in *Task Manager* (`Ctrl`+`Shift`+`Esc`), right-click the box's entry and choose **Go to details**.
- **Where you got the game** (the Releases page or somewhere else; a zip or a setup program), the checksum from step 2, the folder you unpacked it in and what is left in it, and the exact words and path of the “not playable yet” text.
- **What security or cleaning software you have**, and what the Protection history showed.

</details>

## Android phone or tablet

**You need:** Android 8.0 or newer and a phone or tablet whose graphics support Vulkan, version 1.0 or newer (most phones from about 2018 on, and some older ones; some phones have no Vulkan at all and cannot run the game). Support for Vulkan 1.0 was checked on a PC that pretended to be such a system and graphics chip; no phone with Vulkan 1.0 or 1.1, and no Android 8, has run the game. The same file installs on a phone whose Android is 32-bit (some cheap phones are, mainly ones with Android Go) and on one whose Android is 64-bit; the installer picks the right program inside it. The 32-bit program has been compiled, and the game's tests have run as a 32-bit x86 stand-in on a PC; it **has not been started on a 32-bit phone**: if yours is one, please say how it went ([report a problem](#reporting-a-problem)).

**[Download for Android](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-Android.apk)**

1. **Open the downloaded file** (in the notification, or in your *Downloads* or *Files* app).
2. **If Android says it can't install apps from this source**, tap **Settings**, switch on **Allow from this source** for the app you opened the file with (your browser or *Files*), go back, and tap **Install**. Android asks this for every app that does not come from a store.
3. **If Google Play Protect says the app is unrecognised**, tap **More details**, then **Install anyway**. The app is not published in a store, so Google has not seen it before.
4. **Open the game.** The first start copies the game's files into the app, which takes a moment on a black screen; the next starts are quicker. The game plays in landscape.

<details>
<summary>It didn't install or start?</summary>

- **“App not installed”, “not compatible” or “not supported on this device”:** three causes are known and a fourth is possible; check them in this order.
  1. *Your phone is older than Android 8* (*Settings → About phone → Android version*). The game cannot run there.
  2. *An older version of this app, signed with another key, is installed:* uninstall it first.
  3. *Your phone's Android is 32-bit* (some cheap phones are, mainly ones with Android Go). The file of the release holds the 32-bit program next to the 64-bit one (its entries were read on 2026-11-28: `arm64-v8a`, `armeabi-v7a` and `x86_64`), so the file from the [Releases page](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases) installs on such a phone as far as its contents go. A copy from somewhere else, or an old one, may hold only the 64-bit program and be refused: download the current file from the link above. It has not been tried on a 32-bit phone.
  4. *Your phone's graphics report only Vulkan 1.0 and the installer insists on 1.1* (the file still names 1.1, which is expected to matter only to an app store; not verified on a device). The game's own message about Vulkan is the next entry.

  If the current file says the same, please [report it](#reporting-a-problem) with the phone's model, its Android version, the exact words of the message (a screenshot is best), and what a free app that shows the processor's details (such as *Droid Hardware Info*) lists as the supported ABIs or instruction sets (`arm64-v8a`, `armeabi-v7a`, or both). That tells which of these it is.
- **A message about Vulkan when the game starts:** it usually names the graphics chip and what it reports or lacks (the game needs a Vulkan graphics chip; below Vulkan 1.1 one that allows at least 4 storage buffers in a shader stage and 5 output resources). Please [report it](#reporting-a-problem) with the exact words.
- **The installer says “Failed to allocate … because only 0 allocatable”, “Insufficient storage” or “not enough space”, although the settings show free space:** the number the settings call *free* usually includes a reserve that Android keeps for itself and will not install into (as far as is known: the message is the system's own; it comes before any of the game's code runs, and the size in it, 36,709,234 bytes in one report, was the file's own size then). A phone or tablet with a few hundred MB *free* can still have nothing it may allocate. Free more room (delete downloads and videos, remove apps you do not use, clear the cache of the big ones, *Settings → Battery and device care → Storage* on a Samsung), restart the device, and open the downloaded file again with the phone's own installer (from *Files* or *My Files*). A tool that installs a file “with options” asks the system for the same room; its *Allocate aggressive* switch lets the system empty caches to make it and may get past this message, which has not been tried on a device. Leave a margin of about 2 GB: that is a round figure, not a measured need. The figures that are known add up to about 65 MB (the file, about 37 MB, while it installs, and the first start's copy of the game's files, about 27 MB); the installed game keeps its libraries on top of that, and their size is not given here.
- **The game says it has no space:** it needs about 28 MB free for its copy of the files, besides the app.
- **The game closes by itself a few times on its first start and then works, or a report window says the system stopped it (for example “stop … due to SPEG”):** in a report about a sibling game, that was the phone's own system ending the app; what the system does that for is not known, and nothing has been reported about this game. The first start copies the game's files into the app. The game keeps what an interrupted first start has already copied, so each try should go further than the one before (tested on a PC and on an emulator, never on a phone): open the game again. If it has not opened after about five tries, please [report it](#reporting-a-problem) with the phone's model and Android version. An old copy of the game, from before that was added, began the copy again from nothing at every try, so the same stop could repeat. If, after a power cut or a crash of the whole phone during the first start, the game starts but a level or a picture fails to load, or it closes at once, clear the app's data (*Settings → Apps → Magic Portals → Storage → Clear data*; this erases the medals) and start it again.
- **Anything else:** [report a problem](#reporting-a-problem) with your phone model and its Android version.

</details>

## Linux PC

**You need:** a 64-bit Linux on an x86-64 CPU, from about 2022 on (glibc 2.35 or newer, which Ubuntu 22.04 has), in a desktop session with an X11 display (on a Wayland desktop it needs XWayland, which was not tried), a Vulkan driver (1.0 or newer; an older one than 1.2 has not been tried) with the Vulkan loader, and ALSA for sound. On Debian and Ubuntu:

```
sudo apt install libvulkan1 mesa-vulkan-drivers libasound2
```

(On Ubuntu 24.04 and newer the last package is called `libasound2t64`. NVIDIA's own driver brings its own Vulkan driver, so `mesa-vulkan-drivers` is for AMD and Intel graphics.)

**[Download for Linux](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-Linux.tar.gz)**

1. **Unpack it with `tar`**, which keeps the program's executable bit, in a folder you may write to:
   ```
   tar xzf MagicPortals-Linux.tar.gz
   cd MagicPortals-*-linux-x86_64
   ```
2. **Start the game:**
   ```
   ./MagicPortals
   ```
   in a desktop session (some file managers do not start a program of this kind by a double-click). It must stay next to the folders `assets` and `content`. If you unpacked it some other way and it will not run, `chmod +x MagicPortals` restores the executable bit.

<details>
<summary>It didn't start?</summary>

- **“error while loading shared libraries: libvulkan.so.1”**: install the Vulkan loader (`libvulkan1`).
- **“GLFW could not report the required Vulkan instance extensions”**: the loader is there but no Vulkan driver is. Install your graphics card's driver (`mesa-vulkan-drivers` for AMD and Intel).
- **“version `GLIBC_...' not found”**: the system's C library is older than the one the program needs (2.35).
- **The game says its data was not found:** the program was moved out of its folder. Start it where it was unpacked.
- **Anything else:** read the log, `magicportals.log` in your temporary folder (usually `/tmp`), and [report a problem](#reporting-a-problem) with it.

</details>

## Mac

**You need:** macOS 13.3 or newer, and a Mac whose graphics give the program Vulkan through MoltenVK (only a virtual Apple-silicon graphics card was tried). One app holds code for both Apple-silicon and Intel Macs; the one test Mac was Apple-silicon, so only that half is thought to have started with the game. **What is known:** nobody has started it on a real Mac. A GitHub test Mac signed the app again with the game inside it and started it in five languages on a virtual graphics card; how it looks, plays and sounds on a real Mac is not known, and the Intel half has not run with the game in it at all.

**[Download for Mac](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-macOS.zip)**

1. **Check the download first:** `shasum -a 256 MagicPortals-macOS.zip` in the Terminal must print the line for it in [`SHA256SUMS.txt`](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/SHA256SUMS.txt). Do this before you override any of macOS's checks.
2. **Open the zip** (double-click it in Finder). It holds a folder `MagicPortals` with `MagicPortals.app`, a `READ ME FIRST.txt`, and the licence and notices. Put the app wherever you like.
3. **Open the app.** macOS is expected to stop it the first time with a message that it cannot check the app for malicious software (the wording depends on the macOS version; nothing was tried). The app is signed only "ad hoc", which names no developer, and Apple has not notarised it. That is a fact about the file and not a finding about its contents; the checksums let you check that you have the file that was published.
4. **To allow it,** on macOS 15: dismiss the message, open *System Settings*, *Privacy & Security*, find the line about MagicPortals and choose **Open Anyway**. On macOS 13 and 14: hold **Control**, click the app, choose **Open**, then **Open** again. These are the usual steps for an app from outside the App Store; none has been tried with this app. Later versions (macOS 26 and newer) are not described here and nothing was tried on them: follow the prompt on screen and Apple's own page on opening an app from outside the App Store.
5. **Some people instead run, in the Terminal,** `xattr -dr com.apple.quarantine ` followed by the app (type the command, then drag the app into the window to fill in its path). That is a shortcut from the community rather than one of Apple's own steps (inferred), it removes the mark that makes macOS check the app, and it is not tried with this app: use it only after step 1 matched.

<details>
<summary>It didn't open or start?</summary>

- **"Damaged and can't be opened":** the file may have been changed on the way. Download it again, check it against `SHA256SUMS.txt` (`shasum -a 256 MagicPortals-macOS.zip`) and open the zip with Finder.
- **Anything else:** [report a problem](#reporting-a-problem) with your Mac's model, its processor (Apple silicon or Intel) and its macOS version. The game's log is in the temporary folder (`magicportals.log`).

</details>

## iPhone and iPad

**You need:** iOS or iPadOS 16.3 or newer on a 64-bit iPhone or iPad with Metal, a computer with a **sideloading tool** (Sideloadly, AltStore or SideStore), and an Apple ID. Those tools are made by other people: the maker of this game has not used, reviewed or vouched for any of them, and they ask you to sign in with your Apple ID, so read each tool's own site and privacy statement first (some people use a separate Apple ID for this). **What is known:** nothing beyond the file itself. It has never been installed or started anywhere, not on a device, not in a simulator and not on a test machine; whether it installs, starts and plays is the open question, and the steps below are what those tools document for any app from outside the App Store, not something tried with this one.

**[Download for iPhone and iPad](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/releases/latest/download/MagicPortals-iOS.ipa)**

**Downloading the file on the iPhone or iPad and tapping it does not install it.** That is expected: an app from outside the App Store is put on the device by a sideloading tool, which starts on a computer.

1. **Install a sideloading tool** and follow its own instructions. The file cannot be installed as it is: the tool signs it again with your own Apple ID when it puts it on your device.
2. **Give the tool `MagicPortals-iOS.ipa`** and install it on your iPhone or iPad.
3. **Trust it on the device** (*Settings*, *General*, *VPN & Device Management*) and, on iOS 16 and newer, turn on *Developer Mode* (*Settings*, *Privacy & Security*) if the device asks, as the tools describe. Developer Mode is a setting meant for developers that Apple says lowers the device's security; it can be turned off again (from Apple's documentation, not tried here).
4. **A free Apple ID** limits an app installed this way to seven days: after that it stops opening and has to be installed again (that is how the tools and Apple document it; not tried here). The icon is a placeholder.
5. **The app turns on file sharing:** its *Documents* folder shows in the Files app, and a small flags file left there is read at the next start (`docs/apple.md` section 10, APPLE-21). Nothing was installed to see what else is kept there.

## Playing

**On a computer**, `←` `→` or `A` `D` (`Q` `D` on a French keyboard) walk and a click where you want a portal shoots it; the buttons at the top restart, pause and clear your portals (`R` restarts the level, `Esc` pauses). `F11` or `Alt`+`Enter` switches full screen, and so does *Fullscreen* in Options (the gear on the main menu); the game remembers it. The on-screen walk arrows are off on a computer; *Walk arrows* in Options shows them (meant for a touch screen with no keyboard to hand; not tried on one). On a Mac, `Alt` is the `Option` key, and the system may take `F11` for itself (not tried).

**On a phone or tablet** the modern on-screen controls are the default: the two arrows in the bottom corners walk, a touch where you want a portal shoots it, and the buttons at the top restart, pause and clear your portals.

The original's classic layout is one tile away in Options, where *Adjust controls* also changes the size, opacity and place of the modern ones (on a computer, while the walk arrows are on). [The README](../README.md#controls) has the list.

## Where the game keeps things

Your medals, the sound and music switches, your achievements, your choice of controls, your full-screen and walk-arrow choices on a computer (`desktop.json`), your choice of language (`language.json`) and of frame rate (`framerate.json`) are kept between runs, in `%APPDATA%\Magic Portals` on Windows, `~/.local/share/Magic Portals` on Linux, `~/Library/Application Support/Magic Portals` on a Mac, and in the app's own storage on Android and on an iPhone or iPad (uninstalling the app removes them; on an iPhone this is inferred, never seen). On a Mac the game also keeps a copy of its shaders and a pipeline cache in `~/Library/Caches/com.ivancvetanovic.magicportals`, made again at each start (the cache's place is inferred from the log), so delete that folder too when you remove the game; on an iPhone or iPad the same is expected in the app's own `Library/Caches` (inferred, never seen). To start from nothing, delete that folder. The game changes nothing else outside its own folder (and a log and a cache of files it can make again in the temporary folder). To remove the game, delete its folder and, if you like, the one above.

## Reporting a problem

[Report a problem](https://github.com/IvanCvetanovic/Magic-Portals-Enhanced/issues/new/choose): the form asks for what a fix needs (your system and its version, your graphics card and the game version) and for the log. Do not attach the game's files.
