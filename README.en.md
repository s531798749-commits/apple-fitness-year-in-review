# Apple Fitness Year in Review

[中文教程](README.md) · **English guide** · [Download the project ZIP](https://github.com/s531798749-commits/apple-fitness-year-in-review/archive/refs/heads/main.zip) · [Storyboard](docs/storyboard.jpg)

Turn an Apple Health export into a **39.2-second** vertical video at 60 fps. Choose English or Chinese, add an optional soundtrack, and check the numbers before sharing. Both editions process your files locally without an account.

| Platform | Start here | Output |
| --- | --- | --- |
| Windows 10 / 11 | [Offline browser guide](#windows) · Open `Windows.html` in Edge or Chrome | 1080p or 4K with upscaled motion |
| macOS 13+ | [Mac guide](#mac) · Open `AppleFitness.command` | Both 1080p and native 4K |

![English video frames rendered from fictional data](docs/preview-en.jpg)

## First run

Select **Try sample** in the Windows edition to try fictional data without a Health export. Mac users can [run the demo](#try-the-demo). You can also [use the prompt](#using-the-prompt).

### 1. Export your data from iPhone

1. If you use an Apple Watch, wait for it to sync with your iPhone.
2. Open **Health**. Tap **Summary** or **Browse**, then tap your profile picture or initials.
3. Tap **Export All Health Data**. When the export is ready, transfer the ZIP securely to your computer. You can use AirDrop on a Mac. Keep the file in a local folder you can write to. [Apple’s export instructions](https://support.apple.com/guide/iphone/share-your-health-data-iph5ede58c3d/ios)

> Unzip the **project** you download from GitHub. Keep the **Health** ZIP intact. It can contain identifying information, routes and other sensitive records. Keep it out of GitHub, including issues and support requests.

<a id="windows"></a>
### 2A. Windows offline edition

1. [Download the project ZIP](https://github.com/s531798749-commits/apple-fitness-year-in-review/archive/refs/heads/main.zip). Right-click it and choose **Extract All**. Keep `Windows.html` next to the `windows` folder. Open the extracted copy outside the ZIP viewer.
2. Open `Windows.html` in a recent version of **Microsoft Edge** or **Google Chrome**. You can disconnect from the internet. No Python, FFmpeg or local server is needed.
3. Select **English** in the upper right. Click **Choose file**, select the unmodified iPhone ZIP or its main HealthData XML, then **Check your numbers**. The report uses the year of the export.
4. Optionally select **Choose audio**. Start with 1080p, click **Create MP4**, keep the tab open, then select **Save video**. Save the result before changing languages or files. The browser controls where downloads are stored.
5. Export again for another language or resolution. The Windows edition uses the original 1080p text-free animation. The 4K setting scales the motion to 2160×3840 and draws text and charts at 4K. Use the Mac app for native 4K animation.

The browser needs WebCodecs with H.264 decoding and encoding. Audio also requires AAC encoding. On an encoding error, try 1080p with audio removed. Older devices or browsers with restricted media features may lack the necessary codecs. Save the text report separately if needed.

<a id="mac"></a>
### 2B. Launch the Mac app

1. [Download the project](https://github.com/s531798749-commits/apple-fitness-year-in-review/archive/refs/heads/main.zip) and unzip it.
2. If you already have Xcode or the Command Line Tools for Xcode, skip this step. Otherwise open Terminal, run `xcode-select --install`, and complete the installation. [Apple’s setup guide](https://developer.apple.com/documentation/xcode/installing-the-command-line-tools/)
3. Open the extracted folder and double-click **AppleFitness.command**. It builds the app locally and launches it. For future runs, open `build/AppleFitnessYear.app` directly.

If double-clicking does not work, open Terminal. Type `cd` followed by a space, drag the extracted folder into the window, and press Return. Review the project before running these commands.

```sh
make app
open build/AppleFitnessYear.app
```

### 3. Choose a language and export on Mac

<p align="center"><img src="docs/app-en.jpg" width="460" alt="Mac app with English selected and controls for a Health ZIP, music and video export"></p>

| Control | What to do |
| --- | --- |
| **English** | Click English below the title. This switches the interface, video text and report. The default is Chinese. |
| **Choose ZIP…** | Select the original ZIP from Apple Health. |
| **Add audio…** | Pick a local audio or video file you have permission to use. Skip this for a silent video. |
| **Export 1080p and 4K videos** | Leave the app running. When it finishes, click **Open output folder**. |

Look for the new folder beside your Health ZIP. Check `Report.txt` before sharing either MP4. The 1080p file uses H.264 and the 4K file uses HEVC. To keep both languages, switch languages and export again. Each export creates a new folder.

The soundtrack plays once from the beginning at its original speed. Volume fades over the final four seconds. Shorter tracks fade over at most half their length, followed by silence.

## Reading the report

- **Body Trends** shows your first and latest weight and body fat measurements. It draws each trend using weekly medians. A single recorded day has no change value. With neither measurement available, the video skips this scene.
- **Move** shows active calories, monthly totals and your highest day. Daily activity summaries take priority. Active energy samples fill missing days when available.
- **Exercise** counts strength training, walks and runs, stair climbing and cycling. Overlapping sessions in the same group merge. Workouts outside these four groups are excluded by default. The Chinese heading 爬坡 covers walks and runs regardless of incline.
- **Stand** shows estimated steps and walking and running distance. Watch records take priority over lower-ranked sources for overlapping time periods. The marathon figure compares distance with 42.195 km. It does not count races completed.

## Using the prompt

The [full production prompt](docs/prompt.txt) is in Chinese. To request an English video, paste this sentence before the prompt in a tool that supports video editing.

> Render all on-screen text and dates in English. Use metric units, English month names and the English preview as a layout reference. Use only my supplied totals and soundtrack.

Open `docs/prompt.html` locally to copy the prompt in one piece or three parts. Try fictional data first. Prefer a de-identified summary when using an online service. Results vary by tool. For the original animations, run `make share` on a Mac. Use file 04 in the kit as a silent background. If both body measurements are missing, replace its first 505 frames with file 05. The kit uses synthetic data and silent video.

## Troubleshooting

**Why does the report end today?** The app starts on January 1 of the export year and ends on the export date. Only synced records are available for the last day. Use the Mac command line below to select a previous year.

**Why do my totals differ from my watch?** Check the workout groups and overlaps above. The app distributes fractional minutes across groups so the displayed breakdown matches the total. Set `INCLUDE_OTHER_WORKOUTS` to `1` in [src/config.h](src/config.h) and rebuild to include a fifth group.

**What if export fails?** Check that you selected the original Health ZIP, its folder is writable and the disk has space. Try without audio, then use `check` below to inspect your data locally. If you report an issue, remove personal information from error messages.

## Try the demo

Run these commands in the Mac project folder. For browser tests see the [cross-platform guide](windows/README.md). Tests and sample generation use the Python 3 standard library. The Mac app itself builds with Apple’s command line tools and system frameworks.

```sh
make test       # Run automated checks
make sample     # Create build/synthetic.zip and print the sample totals
make demo       # Render the silent demo in Chinese
make share      # Create build/fitness-prompt-kit.zip
```

After `make sample`, try the English commands below. Quote paths that contain spaces. The empty string skips audio. You can replace it with a local audio path and optionally specify a year.

```sh
build/Render "build/synthetic.zip" build check --lang en
build/Render "build/synthetic.zip" build preview --lang en
build/Render "build/synthetic.zip" build render "" 2025 --lang en
```

Use `check` for a text summary, `preview` for stills, or `render` for both videos. The `full` mode also requires coverage through December 31. To customize the closing credit, edit `CREDIT_EN` or `CREDIT` in [src/config.h](src/config.h) and rebuild. Keep personal changes local.

[MIT License](LICENSE) · Independent community project, unaffiliated with Apple. System fonts and symbols are provided by macOS at runtime. No songs are included.
