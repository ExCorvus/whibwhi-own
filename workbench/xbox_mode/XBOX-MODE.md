# Xbox mode on this PC: what it is, why it is missing, how to get it

Research done on 2026-11-29. Nothing on the PC was changed: I only read web pages, some registry values and the list of installed apps.
Marks: **OFFICIAL** = Microsoft's own page. **REPORTED** = a named tech news site. **FORUM** = forum, Q&A thread or a community tool's own page (hearsay).
A forum thread hosted on a Microsoft site counts as FORUM. That includes replies by Microsoft "External Staff" moderators.

## In plain words

- Xbox mode is a full-screen start screen that you drive with the controller. It opens the Xbox app as the home screen, and every game runs full screen.
- Microsoft is switching it on slowly, one PC at a time, from its own servers, and only in "select markets". The code for it is already on this PC.
- [a personal detail of ExCorvus's PC or day taken out]
- A French user on the same Windows version, with a desktop PC like this one, still had no Xbox mode in September. Microsoft's moderator could only say "wait".
- So the most likely reason is the region, plus the slow rollout. An out-of-date app on this PC is not the likely cause.
- Safest way: in Windows Update, turn on "Get the latest updates as soon as they are available". Update the Xbox app and Game Bar in the Store, restart, and wait.
- For a European PC this may not be enough: no source shows the normal way working inside Europe.
- Forcing it on takes a free downloaded tool that flips hidden Windows switches. On European PCs, people also had to make Windows forget the region it was set up with.
- Risks of forcing it: it is not supported, and Windows can hide it again after an update. People reported the PC sometimes starting to the normal desktop, broken buttons, and the on-screen keyboard glitching at sign-in. The community tool itself warns about crashes and, at worst, having to reinstall Windows.
- I found no report of a broken Start menu, broken Settings or a lost sign-in.
- Once it is on, the Windows key plus F11 switches it on and off. A program that you added to the Xbox app by hand shows up in its library and can be started there.

## 1. Name, where the switch is, official requirements

- **Name today: "Xbox mode".** It was formerly called "full screen experience" (FSE).
  - **OFFICIAL**: Xbox Wire, "Xbox Mode Begins Rolling Out to Players on Windows 11 PCs Today", Jason Ronald, 2026-04-30, https://news.xbox.com/en-us/2026/04/30/xbox-mode-pc-windows-11/ ("Xbox mode, formerly known as 'full screen experience'").
  - **OFFICIAL**: the latest Release Preview notes write it as "XBOX mode" (Builds 26200.10066 / 26300.10066, KB5132057, 2026-11-13), https://learn.microsoft.com/en-us/windows-insider/release-notes/release-preview-24h2-25h2/build-26200-10066-26300-10066.
  - **REPORTED**: Pureinfotech (2026-08-13 update note of 2026-04-06): it was renamed starting with build 26300.8155 (KB5083822) and 26220.8148. When forced on in the stable channel it may still be labelled "Xbox Full Screen Experience". https://pureinfotech.com/windows-11-enable-xbox-full-screen-experience-any-pc/
- **Where the switch is** (**OFFICIAL**, KB5070297 "Windows Gaming: Full screen experience", first published 2025-10-20, current text read 2026-11-29, https://support.microsoft.com/en-us/servicing/os/windows/docs/2025/10/windows-gaming-full-screen-experience):
  - **Desktops and other non-handheld PCs:** Start > Settings > Gaming > Xbox mode > turn on **Enable Xbox mode**. This adds entry points in Game Bar and the Xbox app. Turning on **Show Xbox mode in Task View** is optional.
  - **Handhelds:** Settings > Gaming > Xbox mode > **Choose home app** (choosing "None" turns it off). Turning on **Enter Xbox mode on startup** is optional.
- **Requirements Microsoft names:**
  - **OFFICIAL**, KB5070297: "Xbox mode requires Windows 11 version 24H2 or later, and is only available in supported markets."
  - **OFFICIAL**, Xbox Wire 2026-04-30: rolling out "in select markets to Windows 11 PCs, including laptops, desktops, and tablets"; "Some players in select markets ... today, with availability expanding to more players in those markets over the next several weeks."
  - **OFFICIAL**, KB5083631 "April 30, 2026 - KB5083631 (OS Builds 26200.8328 and 26100.8328) Preview" (listed under gradual rollout): "[Gaming] New! Xbox mode is available on Windows 11 PCs, including laptops, desktops, and tablets." https://support.microsoft.com/en-us/servicing/os/windows-11/2026/04/april-30-2026-kb5083631-os-builds-26200-8328-and-26100-8328-preview
  - Microsoft publishes **no list of markets**. I found no official minimum Xbox app version and no account requirement. **REPORTED**: Windows Latest, 2026-05-13, "Microsoft has not provided a definitive list of supported countries". https://www.windowslatest.com/2026/05/13/microsoft-warns-windows-11s-xbox-mode-wont-show-up-yet-even-as-the-rollout-expands-to-more-users-today/
  - **OFFICIAL**: 26H2 is build 26300 in Microsoft's normal release channels (Release Preview notes above). This PC's build, 26300.9974, is therefore a regular 26H2 build and is new enough.

## 2. Why it can be missing on an up-to-date desktop PC

**What I measured on this PC (read-only):**
- Windows: DisplayVersion 26H2, build 26300, revision 9974.
- [a personal detail of ExCorvus's PC or day taken out]
- User region: `HKCU\Control Panel\International\Geo`: Nation = 14, Name = AT.
- `HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\OEM`: no `DeviceForm` value. `HKLM\SOFTWARE\Microsoft\Windows\CurrentVersion\OEM`: no `DeviceForm` value either.
- The Settings code for the page is present. `C:\Windows\System32\SettingsHandlers_Gaming.dll` (file version 10.0.26100.9818) contains these strings:
  - `SystemSettings_Gaming_GamingPosture_ChooseHomeApp`
  - `..._EnabledAtStartupToggle`
  - `..._EnableFullScreenExperienceToggle`
  - `..._ShowOnDesktopSwitcherToggle`
  - `..._TaskSwitcherNexusInjection`
- Installed apps (filtered): Microsoft.GamingApp 2701.1001.26.0, Microsoft.XboxGamingOverlay 7.326.11042.0, Microsoft.GamingServices 39.119.20001.0, Microsoft.XboxIdentityProvider 12.130.16001.0. I found no separate "Settings" or "Xbox mode" package.
- The FeatureManagement\Overrides key exists and has many subkeys. The feature numbers are not stored there in readable form, so I could not tell whether the Xbox mode switches are set. Checking needs the downloaded tool's query command, which I did not run.

**Reasons given by sources:**
1. **Region (most likely here).**
   - **REPORTED**: Windows Latest, 2026-05-02: "the feature may not show up in the European Economic Area yet." https://www.windowslatest.com/2026/05/02/how-to-force-enable-xbox-mode-in-windows-11-and-why-microsoft-hides-it-explained/
   - **REPORTED**: Talk With Tech (page date not captured): "may not appear in the European Economic Area at all for now"; "readers in the UK and Canada are more likely to have it than those in the EU". https://talkwithtech.com/turn-on-windows-11-xbox-mode/
   - **FORUM**: the community tool's author, 2026-05-14 (GitHub issue #35). On a fresh German install the newer ("native") Xbox mode setup is hidden by Windows "after the first online reboot". Users from English International, Spain and Italy confirmed it, while US and Taiwan were not affected: "Clearly an EU-wide restriction." https://github.com/8bit2qubit/XboxFullScreenExperienceTool/issues/35
   - **FORUM**: issue #34, opened 2026-05-10 ("Newest insider Experimental build 26300.8376 does not have the option to turn on FSE"), was traced to the same EU block. Germany was confirmed. https://github.com/8bit2qubit/XboxFullScreenExperienceTool/issues/34
   - **FORUM, on a Microsoft site, and the closest match to this PC**: learn.microsoft.com Q&A 6000763, 2026-09-11. https://learn.microsoft.com/en-us/answers/questions/6000763/xbox-mode-full-screen-experience-missing-on-window
     - The PC: Windows 11 26H2, build 26300.9539, desktop, France/EEA, Xbox app 2609.1001.15.0.
     - The two commonly named switches were already on: 59765208 at "Service" priority, 58989070 at "ImageOverride" priority.
     - The Settings strings were present, but the Xbox mode page was still missing.
     - The accepted answer came from a Microsoft External Staff moderator. It said availability "may depend on additional rollout or eligibility criteria beyond locally enabled feature flags", including "how the feature is being made available across eligible devices and regions". Advice: update Windows and the Store apps, restart, and wait.
   - Microsoft has **not officially** said that Europe is excluded. The official wording is only "supported markets" or "select markets".
2. **Staged rollout from Microsoft's servers (Controlled Feature Rollout, "CFR").**
   - **REPORTED**: Windows Latest, 2026-05-13, and TechRadar, Isaiah Williams, 2026-05-13: the code is present but kept dormant behind a server-side switch, and is opened to more PCs over time. https://www.techradar.com/computing/windows/if-youre-wondering-why-microsofts-xbox-mode-is-still-missing-after-installing-the-latest-windows-11-update-heres-why
   - **FORUM, on a Microsoft site**: Q&A 5880948, moderator Clary-N (Microsoft External Staff), 2026-05-09. Rollout is "targeted per device", not per account, based on "hardware configuration, device type (desktop vs. laptop), region and telemetry signals". https://learn.microsoft.com/en-us/answers/questions/5880948/xbox-mode-missing-on-build-26200-8328-kb5083631
3. **Separately updated parts.**
   - The page itself is part of Windows (the system file above) and is updated by the normal monthly Windows updates. It is not a Store package. On this PC that file is present and current.
   - The Store apps can matter:
     - **REPORTED**, Talk With Tech: "An old app can hide the option."
     - **FORUM**, the community tool's README: if "Choose home app" is missing, update **Xbox** and **Xbox Game Bar** in the Microsoft Store (Downloads/Library > "Check for updates", "may need to run ... twice").
   - Both apps are current on this PC.
   - I found no source naming the "Windows Feature Experience Pack" as the cause.
4. **Desktop PCs get a smaller version.**
   - **FORUM**, community tool README (read 2026-11-29): the version rolled out to regular PCs has no "Choose home app" and no automatic start at sign-in. Handhelds get the fuller version.
   - **OFFICIAL**, KB5070297: the desktop page only lists "Enable Xbox mode" and "Show Xbox mode in Task View", which matches this.
- **Known bug:** I found no source that treats the missing entry as a bug.

## 3. Ordinary, supported ways

- **OFFICIAL** (Xbox Wire, 2026-04-30): Settings > Windows Update > turn on **"Get the latest updates as soon as they are available"**. "Once the update is available on your device", you can enter Xbox mode.
- **FORUM, on a Microsoft site** (moderator answers above): fully update Windows, update the Xbox app, Gaming Services and Game Bar in the Microsoft Store, restart, and check Settings > Gaming again. If it is still missing, wait for later updates.
- **REPORTED**: Pureinfotech, 2026-08-13 (rollout began with build 26200.8457 on 2026-05-12), and Windows Latest, 2026-05-13: it was included in the April 30 optional update (KB5083631) and in the May 2026 Patch Tuesday update (KB5089549). This PC is on a much newer build, so no particular update is missing.
- I found no supported way to choose the region for Xbox mode, and no official sign-up or waiting list.
- On a European PC, no source shows the ordinary way working. The French 26H2 case above still did not have Xbox mode in September 2026.

## 4. Forcing it on (none of this is supported by Microsoft)

The usual tool is **ViVeTool**, a free command-line tool for Windows' hidden feature switches (https://github.com/thebookisclosed/ViVe). It has to be downloaded. Run it from an administrator Command Prompt.

**A. ViVeTool, two feature numbers**
- **REPORTED**: Pureinfotech, 2026-08-13, tested in August 2026 on Windows 11 25H2 in a virtual machine:
  - Enable: `vivetool /enable /id:59765208,58989070`, then restart.
  - Undo: `vivetool /disable /id:59765208,58989070`
- **REPORTED**: Windows Latest, 2026-05-02. It needs KB5083631 / build 26200.8328 or higher:
  - Enable: `vivetool /enable /id:58989070,59765208`
  - Undo: `vivetool /disable /id:58989070,59765208`, or turn off "Enable Xbox mode" in Settings.
- **REPORTED**: Talk With Tech: the same numbers. "Swap enable for disable to undo it."
- **REPORTED**: Twice the bits, "David", 2026-05-01: only `vivetool /enable /id:59765208`, then restart. https://twicethebits.com/2026/05/01/xbox-mode-isnt-available-in-your-region-yet-heres-how-to-turn-it-on-anyway/
- Sources disagree on whether one number or two are needed. The order of the numbers does not matter.
- For 26300 / 26H2: no news site reports this method on build 26300. The only 26300 report is the French 26H2 case: both numbers were already on and the page was still missing. So on a European 26300 PC this alone is reported **not** to be enough.

**B. The community "Xbox Full Screen Experience Tool" (FORUM: open-source tool on GitHub; also described by REPORTED Pureinfotech, 2026-08-13)**
- Page: https://github.com/8bit2qubit/XboxFullscreenExperienceTool (README, source code, issues and releases, read 2026-11-29).
- It is an .msi installer. It needs Windows 11 24H2 build 26100.7019 or later.
- It treats these builds as "native" (no screen-size trick needed): 26100.8328+, 26200.8328+, 26220.7271+, **26300.7674+**, 28020.1362+. **So build family 26300 is covered, and this PC's 26300.9974 qualifies.**
- What it changes (from its source file `MainForm.cs`):
  - Feature numbers **52580392, 50902630, 59765208**. On older ("legacy") builds only 52580392 and 50902630. Note that this is a different set from method A.
  - Registry: `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion\OEM`, value **`DeviceForm`**, type **REG_DWORD**, data **`0x2E`** (46). This makes the PC report itself as a handheld. The old value is backed up to `DeviceForm.bak`, and restoring deletes the value if there was none before.
  - On older builds, a scheduled task that fakes a small screen size ("PhysPanelCS", or optionally a kernel driver "PhysPanelDrv"). Optionally, touch simulation at startup so the controller can use the on-screen keyboard at sign-in.
- [a personal detail of ExCorvus's PC or day taken out]
- Undo:
  - In the tool: "Disable & Restore", then restart.
  - Or uninstall it in Settings > Apps > Installed apps. According to the README, "the uninstaller reverts all system changes ... and resets the Feature IDs to their default Microsoft-managed state".
- Reported harm and problems:
  - Its own warning: "may cause instability, crashes, data loss, or require OS reinstallation".
  - "Boot race" on the screen-size-trick path (and therefore on European PCs): sometimes the normal desktop wins at sign-in. Xbox mode is then half-broken until you sign out and in again (author, issue #35, 2026-05-14).
  - The Task View button stopped working from KB5074105 (build 26200.7705) on (v0.9.0 release notes). Win + F11 still works.
  - On-screen keyboard (PIN pad) glitches at sign-in if A is pressed too early. The release notes call this a Microsoft LogonUI bug.
  - Issues also report:
    - "Xbox Mode won't start; it keeps going to the desktop" (#40, 2026-09-28)
    - Xbox mode unavailable after disabling and re-enabling (#32)
    - no on-screen keyboard at logon (#25)
    - screen rotation broken on tablets (#24)
    - a startup setting that visually reverts (#37)
  - I found no report of a broken Start menu, broken Settings or a lost sign-in.

**C. The older registry-only step (handhelds, 2025)**
- **REPORTED**: Pureinfotech, 2025-09-19, updated 2025-11-25, https://pureinfotech.com/enable-xbox-full-experience-windows-11/
  - Create `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion\OEM`, DWORD (32-bit) `DeviceForm` = `2e` (hex), then restart. This is the same value the tool uses.
  - Undo (not stated in the source): delete the `DeviceForm` value. On this PC it does not exist today.

**D. Getting past the European block (FORUM only)**
- Tool author, 2026-05-15, issue #34 comment, https://github.com/8bit2qubit/XboxFullScreenExperienceTool/issues/34:
  1. Settings > Time & language > Language & region: set Country or region to **United States** or **Taiwan**.
  2. In regedit, **delete the whole key** `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Control Panel\DeviceRegion`.
  3. Restart. Check that "Device setup region" has changed, then re-enable the tool.
- A user in Germany confirmed it worked (2026-05-15).
- [a personal detail of ExCorvus's PC or day taken out]
- Side effects are not described either. My inference, not a source: the device region is fixed when Windows is set up and decides region-based behaviour, so changing it can alter other region-dependent Windows behaviour.

**Microsoft's own view of forcing:** the moderator answer on the French 26H2 thread says local feature switches alone may not decide availability (**FORUM, on a Microsoft site**, 2026-09-11).

## 5. Entering and leaving; hand-added programs

- **Enter** (**OFFICIAL**, KB5070297):
  - Game Bar (Win + G or the Xbox button) > Settings
  - Task View (Win + Tab)
  - **Win + F11**
  - On desktops also from the Xbox app. **OFFICIAL**, KB5083631: "Enter Xbox mode from the Xbox app, Game Bar settings, or by pressing Windows logo key + F11". **REPORTED**: Windows Latest, 2026-05-02: a button at the top right of the Xbox app.
- **Leave** (**OFFICIAL**, KB5070297): Game Bar settings or Task View > Windows Desktop, or **Win + F11** again.
- **Inside the mode** (**OFFICIAL**, KB5070297):
  - Task View is opened with Win + Tab or a **long press on the Xbox button**. Move with the left stick or LB/RB, press A to switch to an item, X to close it.
  - The Game Bar **Home** button returns to the home app, and its **Library** button opens the game library.
  - Only one window is shown at a time, apps run full screen where possible, and apps that do not support full screen are shown on a black background.
  - **OFFICIAL** (Release Preview notes, 2026-11-13): Quick settings are being added to the Task View bar in Xbox mode.
- **Programs added by hand ("add your own game", an .exe)**:
  - **REPORTED**: OC3D, 2026-03-18, via Windows Central, https://overclock3d.net/news/storage/the-xbox-app-now-supports-manually-added-3rd-party-games/
    - Xbox app > My Library > "+" (top right) > pick from the suggestions or browse to the file.
    - You can set the name, command-line arguments and artwork.
  - **OFFICIAL** (search snippet only, the page could not be read as text): support.xbox.com "How to add games and apps to your XBOX library on PC and handheld". First enable the My Apps tab: profile picture > Settings > Library & Extensions > My Apps > "Display My apps in Library". https://support.xbox.com/en-AU/help/games-apps/game-setup-and-play/add-games-apps-pc-library
  - **REPORTED** (fan site): ROG Ally Life, 2026-03-13, "You Can Finally Add Any Game Or App To Your Xbox Mode Library". The added item shows in the library and can be edited or removed. https://rogallylife.com/2026/03/13/add-any-game-app-to-xbox-mode-library/
  - **OFFICIAL** (Xbox Wire): Xbox mode's home is the Xbox app with its library, including "installed games from leading PC storefronts".
  - Conclusion: a hand-added program sits in the same Xbox app library that Xbox mode shows, and is started from there. This is reported for handhelds. I found no source that tests it on a desktop PC in Xbox mode.

## What I could not establish

- An official Microsoft statement that the European Economic Area is excluded, why, or when that ends. Officially it is only "select / supported markets", with no list.
- Whether Microsoft's server-side switch for this PC is off, or whether the hidden feature switches are already set here. Checking needs the downloaded tool's query command, which I did not run.
- Any report from a news site (not a forum) of forcing it on build family 26300 / 26H2. The only 26300 reports are FORUM: the GitHub issues from May 2026 and the French Q&A case from September 2026.
- Whether the European workaround (D) has side effects on other region-based Windows behaviour. No source describes them.
- An official minimum Xbox app version, or an account requirement.
- A source from October or November 2026 saying the European block was lifted. I found none either way; the latest Europe-related evidence is from September 2026.
- An official text confirming that hand-added .exe programs appear inside Xbox mode on a desktop PC. The support page could not be read as text.
- The date of the Talk With Tech page.
