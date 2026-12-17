# SH-101 Clone — CustomDSP

פלאגין סינתיסייזר מונופוני בזמן אמת (VST3 / AU / Standalone) שנבנה ב-JUCE 8 וב-CMake, עם מנוע DSP בסגנון Roland SH-101.

> **הערה על הסביבה שבה נבנה הפרויקט:** הבנייה בפועל בוצעה על שרת Linux. לכן כאן נבנו ונסתקו קובצי Linux VST3 ו-Standalone, ומנוע ה-DSP נבדק אודיו־לית. קובצי macOS (VST3 אוניברסלי ו-AU) לא ניתן לקמפל או להתקין מתוך Linux. הפרויקט כולל את כל הקונפיגורציה והסקריפטים לבנייה ולהתקנה אוטומטית על Mac.

## מה יש בפנים

- **VCO**: Saw ו-Pulse עם PolyBLEP, בקרת Pulse Width, מצבי PWM: `MAN`, `LFO`, `ENV`, וסטיית Analog Drift אטית ב-Pitch וב-PW.
- **Sub Oscillator**: מבוסס על מונה גלגולי ה-VCO (בסגנון 4013): `-1 OCT SQUARE`, `-2 OCT SQUARE`, `-2 OCT PULSE 25%`, ובנוסף `-1 OCT PULSE 25%`.
- **Noise**: לבן / ורוד (מסנן Paul Kellet) עם פילטר עדין סביב 12 kHz ובקרת צבע.
- **Source Mixer**: Pulse, Saw, Sub, Noise.
- **VCF**: פילטר Ladder 4-Pole Zero-Delay-Feedback (24 dB/oct) עם רוויה `tanh` בכל שלב, מגביל משוב לא לינארי, חיתוך תואם ל-`tan(π fc / fs)`, Self-Oscillation מעל Resonance 1.00, Bass Compensation, Env Amount דו-כיווני, LFO Amount, Key Tracking, Drive.
- **Envelope**: ADSR משותף ל-VCF ול-VCA, טווחים מהירים (Attack 1.5 ms–4 s, Decay/Release 2 ms–10 s), מצב VCA `ENV` או `GATE`.
- **LFO**: Triangle, Square, Random S&H, Noise; Rate 0.05–50 Hz; ניתוב ל-Pitch (עד ±2 סמיטונים), PWM (דרך כפתור PW/PWM) ול-Cutoff (עד ±3 אוקטבות).
- **Monophonic voice**: Legato / Retrigger, Portamento אקספוננציאלי (0–2.5 s ל-95%), Pitch Bend עם טווח 2/3/4/5/7/12 סמיטונים.
- **Arpeggiator**: UP, DOWN, UP-DOWN, RANDOM; 1/4, 1/8, 1/16, 1/8T, 1/16T; 1–3 אוקטבות; Gate; מסונכרן ל-BPM של המארח.
- **GUI**: פאנל וינטג' אפור-כסוף-כחול עם אזורי צבע בסגנון SH-101, נובים, פיידרים אנכיים, מתגי בחירה, אוסילוסקופ/מטר ווליום קטן בכותרת, הכל מחובר ל-APVTS.
- **Real-Time Safe**: אין `malloc`/`new` ואין נעילות ב-`processBlock`. כל המערכים בגודל קבוע. Oversampling ‏4x עם מסנן FIR equiripple.
- **Output safety**: רוויה רכה ב-OS, רוויה נוספת אחרי הדצימציה ותקרה קשה של ±0.97 (כ-0.3- dB מתחת ל-0 dBFS).

## מבנה הפרויקט

```
CMakeLists.txt                  FetchContent של JUCE 8.0.18-security + targets + Post-Build ל-macOS
Source/
  Parameters.h                  מזהי פרמטרים ו-APVTS layout
  DSP/SH101Engine.h             מנוע ה-DSP (ללא תלות ב-wrapper)
  PluginProcessor.h/.cpp        AudioProcessor, APVTS, MIDI, Arpeggiator, state
  PluginEditor.h/.cpp           GUI, LookAndFeel, Scope/Level meter
  ScopeBuffer.h                 Ring buffer lock-free לתצוגה
Tests/
  RenderHarness.cpp             SH101Render — מייצר 12 קובצי בדיקה
  SelfTest.cpp                  SH101SelfTest — בדיקות יציבות ובטיחות
  PluginSmoke.cpp               SH101PluginSmoke — בדיקת AudioProcessor, APVTS, Arp, State, צילום GUI
  analyze_audio.py              ניתוח ספקטרלי, כיול ובדיקות
scripts/build_macos.sh          בנייה + התקנה + אימות AU ב-Mac
docs/TUNING_LOG.md              יומן סבבי הכיול לפי מדידות
artifacts/audio/                קובצי WAV שהופקו (48 kHz, 24-bit)
artifacts/analysis/             REPORT.md, report.json, גרפים
artifacts/ui/sh101_editor.png   צילום ה-GUI שהופק ב-Xvfb ונבדק חזותית
artifacts/validation/           לוג pluginval ו-smoke test
```

## בנייה על macOS (Apple Silicon + Intel)

דרישות: macOS 11 ומעלה, Xcode Command Line Tools, CMake 3.22+, Ninja (אופציונלי).

```bash
xcode-select --install
brew install cmake ninja
# אופציונלי: בדיקת תקינות
brew install --cask pluginval

./scripts/build_macos.sh
```

או ידנית:

```bash
cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-macos --config Release \
  --target SH101Clone_VST3 SH101Clone_AU SH101Clone_Standalone
```

`CMakeLists.txt` מגדיר כברירת מחדל `CMAKE_OSX_ARCHITECTURES="arm64;x86_64"` (Universal Binary) ו-`CMAKE_OSX_DEPLOYMENT_TARGET=11.0`. לבנייה מהירה יותר רק למכונה הנוכחית אפשר להוסיף `-DCMAKE_OSX_ARCHITECTURES=arm64` (או `x86_64`).

### התקנה אוטומטית (Post-Build)

אחרי כל בנייה של target הפורמטים, CMake מעתיק:

- `build-macos/SH101Clone_artefacts/Release/VST3/SH-101 Clone.vst3` → `~/Library/Audio/Plug-Ins/VST3/SH-101 Clone.vst3`
- `build-macos/SH101Clone_artefacts/Release/AU/SH-101 Clone.component` → `~/Library/Audio/Plug-Ins/Components/SH-101 Clone.component`

ולאחר העתקת ה-AU מריץ `killall -9 AudioComponentRegistrar` (עם `|| true`) כדי לגרום ל-CoreAudio לסרוק מחדש. אפשר לכבות עם `-DSH101_AUTO_INSTALL=OFF`.

### אימות ב-Mac

```bash
# רישום מחדש של רכיבי AU (אם צריך)
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aumu Sh01 Cdsp

# אם pluginval מותקן:
pluginval --strictness-level 8 --validate-in-process --verbose \
  "$HOME/Library/Audio/Plug-Ins/VST3/SH-101 Clone.vst3"
pluginval --strictness-level 8 --validate-in-process --verbose \
  "$HOME/Library/Audio/Plug-Ins/Components/SH-101 Clone.component"
```

### CI ב-GitHub Actions

קובץ `.github/workflows/build-macos.yml` מריץ על runner של `macos-14`: בונה VST3 ו-AU אוניברסליים דרך `scripts/build_macos.sh`, בודק `lipo` לשני הארכיטקטורות, מריץ `auval` ו-`pluginval` על ה-VST3 ועל ה-AU, ומעלה שני artifacts:

- `macos-vst3-au-logs` — כל הלוגים (תיקייה `artifacts/ci/`).
- `macos-vst3-au-plugins` — החבילות הבנויות `SH-101 Clone.vst3.zip` ו-`SH-101 Clone.component.zip` (תיקייה `artifacts/plugins/`).

ה-job נכשל אם אחד משלבי הבנייה או האימות נכשל.

אם אין לך Xcode על ה-MacBook: הורד את `macos-vst3-au-plugins`, פתח את ה-zip, והרץ `./scripts/install_macos_artifacts.sh [תיקייה]` (ברירת מחדל: `~/Downloads/macos-vst3-au-plugins`). הסקריפט מתקין את שתי החבילות ל-`~/Library/Audio/Plug-Ins/` ומריץ `auval`.

### טעינה ב-Ableton Live

1. `Live → Settings/Preferences → Plug-Ins`.
2. הפעל `Use VST3 Plug-In System Folders` (או הוסף ידנית את `~/Library/Audio/Plug-Ins/VST3` ל-`VST3 Plug-In Custom Folders`).
3. הפעל `Use Audio Units` (ב-Mac).
4. לחץ `Rescan` (לפעמים צריך `Option`-לחיצה על Rescan לניקוי קאש). אם הפלאגין לא מופיע, הפעל מחדש את Live.
5. ב-Browser: `Plug-ins → VST3 → CustomDSP → SH-101 Clone` או `Plug-ins → Audio Units → CustomDSP → SH-101 Clone`.
6. צור מסלול MIDI, טען את הפלאגין, ונגן. ה-Arpeggiator משתמש ב-BPM של Live כאשר הוא מופעל.

## בנייה ובדיקה על Linux (מה שנעשה בפועל)

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target SH101Clone_VST3 SH101Clone_Standalone SH101Render SH101SelfTest SH101PluginSmoke

./build/SH101SelfTest_artefacts/Release/SH101SelfTest
./build/SH101Render_artefacts/Release/SH101Render artifacts/audio 48000
./build/SH101PluginSmoke_artefacts/Release/SH101PluginSmoke
python3 Tests/analyze_audio.py artifacts/audio artifacts/analysis
```

ה-renderer והניתוח דורשים Python עם `numpy`, `scipy`, `soundfile`, `matplotlib` (לדוגמה ב-venv).

## בדיקות אודיו וסבבי כיול

המדדים המלאים נמצאים ב-[artifacts/analysis/REPORT.md](artifacts/analysis/REPORT.md), הגרפים ב-[artifacts/analysis/summary.png](artifacts/analysis/summary.png) וב-[artifacts/analysis/portamento.png](artifacts/analysis/portamento.png). יומן הכיול נמצא ב-[docs/TUNING_LOG.md](docs/TUNING_LOG.md).

תקציר התוצאות האחרונות (52/52 בדיקות עברו ב-13 קבצי WAV):

- כ VCO: שגיאה מקסימלית **0.18 סנט** ב-C2/G2/C3.
- Self-oscillation ב-440 Hz: **439.76 Hz** (‎-0.96 סנט), THD (H2–H6) **2.18%**, RMS ‎-14.0 dBFS.
- סוויפ פילטר 90 Hz→6 kHz→80 Hz: אנרגיית 1.5–9 kHz עלתה **+95.5 dB**, מרכז ספקטרום מעל 110 Hz עלה **3.2x**, אנרגיית 20–110 Hz ירדה רק **‎-2.94 dB**.
- Bass pluck: אנרגיית 20–110 Hz בתוך **1.45 dB** מהסך הכול, פיזור עוצמה בין תווים **1.57 dB**.
- Aliasing ב-C6 saw: **‎-52.0 dB** ביחס לסך ההרמוניות (הרכיב החזק ביותר ב-23.9 kHz, ‎-53.2 dB ביחס ליסוד).
- PWM: יחס H2/H1 נע בטווח של **24.3 dB**.
- Portamento 0.35 s: נקודת הסיום G2 שגויה ב-‎-3.1 סנט; החזרה ל-G2 השמור עובדת (+2.2 סנט).
- VCA GATE: הקשה קצרה נשמעת ונחתכת מיד; תו ארוך יציב (‎-0.04 dB לאורך ההחזקה).
- Pitch Bend ±7 סמיטונים: שגיאה מקסימלית **0.11 סנט**.
- Stress (כל המקורות ב-1.0, Resonance 1.05, Master ‎+6 dB): ללא NaN/Inf, ללא דגימות מעל 0.99, פסגה 0.951.
- Arpeggiator דרך ה-AudioProcessor האמיתי: 16 צעדים במחזור C2–E2–G2, מרווח 1/16 ב-120 BPM (6000 דגימות, נצפה 6016 בגלל רזולוציית בלוק של 128), עצירה תוך צעד אחד לאחר שחרור המקשים. הקובץ `12_arp_plugin.wav` נבדק גם הוא בניתוח (52/52).
- `SH101PluginSmoke`: כל הבדיקות עברו, כולל שמירה/שחזור State, Latency 67 דגימות, ו-GUI snapshot בגודל 1200×660.
- `pluginval` strictness level 5 על ה-VST3 של Linux: `SUCCESS`. הלוג ב-[artifacts/validation/pluginval_linux_vst3_level5.log](artifacts/validation/pluginval_linux_vst3_level5.log).

### מה כוונן בעקבות המדידות

1. **סבב 1**: לולאת המשוב של הפילטר, פרמטרי הכיול, בטיחות היציאה וההשוואה למפרט. הבדיקות חשפו שהמגביל הסופי ב-OS לבדו לא הספיק אחרי הדצימציה; נוסף מגביל גם ב-base-rate. תוקן תרחיש הבדיקה של החזרה לתו שמור.
2. **סבב 2**: רעש המקור הוגבר (`noiseGain` 0.32→0.55) לאחר שהרעש המדוד היה חלש ביחס לאוסילטורים, ומדד פתיחת הפילטר הופרד מהבאס (מעל 110 Hz) כדי לא להיות מוטה על ידי הסאב-אוסילטור.
3. **סבב 3**: הוחלף ה-Oversampling מ-IIR polyphase ל-FIR equiripple. Aliasing ירד מ-‎-49.84 dB ל-‎-52.02 dB, ופסגת ה-Stress ירדה מ-0.951 ל-0.876 בבדיקת ה-SelfTest.

## מה נבדק בפועל בסביבת Linux

- נבנו בהצלחה: `SH101Clone_VST3`, `SH101Clone_Standalone`, `SH101Render`, `SH101SelfTest`, `SH101PluginSmoke` (Release, GCC 13.3, JUCE 8.0.18-security).
- `SH101SelfTest`: כל הבדיקות עברו (יציבות, NaN/Inf, Self-Oscillation, Latency 67 דגימות).
- `SH101Render` + `analyze_audio.py`: 13 קבצי WAV, 52/52 בדיקות עברו.
- `SH101PluginSmoke`: כל הבדיקות עברו, כולל Arpeggiator, State, ו-GUI snapshot. הצילום נמצא ב-[artifacts/ui/sh101_editor.png](artifacts/ui/sh101_editor.png) ונבדק חזותית: הכיתוב, הנובים, הפיידרים, מתגי הבחירה והאוסילוסקופ מוצגים כראוי. במהלך הבדיקה התגלה ותוקן באג: תיבות הבחירה הוצגו ריקות כי הפריטים שלהן לא נוספו לפני ה-Attachment; désormais הן מציגות את הערך הנבחר.
- `pluginval` v1.0.4 (Linux) strictness level 5 על ה-VST3: `SUCCESS`. הלוג ב-[artifacts/validation/pluginval_linux_vst3_level5.log](artifacts/validation/pluginval_linux_vst3_level5.log).
- הערה לסביבת Linux בלבד: כדי ש-JUCE ימצא גופנים ב-Xvfb היה צריך `JUCE_FONT_PATH` ו-`FONTCONFIG_FILE`; ב-macOS המערכת מספקת גופנים דרך CoreText ואין צורך בכך.

## הערות כנות ומגבלות

- **אין בפרויקט קובץ `reference_101.wav`**, ולכן לא בוצעה התאמת A/B לקובץ ייחוס. כל הכיול הוא מול המפרט והפיזיקה של SH-101/IR3109 ומדדים מוחלטים. אם תוסיף `reference_101.wav` לשורש הפרויקט, `Tests/analyze_audio.py` יזהה אותו ויפיק לו סטטיסטיקות וספקטרום; עדיין לא בוצעה התאמת פרמטרים אוטומטית מולו.
- **הפילטר** הוא מודל Ladder ZDF דיגיטלי בסגנון IR3109, לא סימולציית טרנזיסטורים ברמת SPICE. הוא נבנה להיות מוזיקלי, יציב ונקי מצרימות; ייתכנו הבדלים עדינים מהיחידה האנלוגית המקורית.
- **ה-Sub Oscillator** כולל ארבעה מצבים; שלושת הראשונים תואמים את החומרה, והרביעי (`-1 OCT PULSE 25%`) נוסף לבקשת המשתמש.
- **ה-Arpeggiator** הוא בסיסי ואינו מחליף את ה-Sequencer בעל 100 הצעדים של SH-101. יש לבדוק אותו ב-Ableton מול סשן אמיתי (טעינת MIDI, סנכרון BPM, שינוי גודל בלוק).
- **קובצי macOS (VST3 אוניברסלי ו-AU) לא נבנו ולא הותקנו כאן**, כי הסביבה היא Linux. поэтому גם `auval` ו-`pluginval` על AU לא הורצו. הסקריפט `scripts/build_macos.sh` והשלב Post-Build ב-`CMakeLists.txt` מוכנים, אך טרם הורצו על Mac אמיתי; ייתכנו שגיאות קומפילציה קטנות תחת Clang/Mac שלא נראו תחת GCC/Linux.
- **ה-GUI נבדק חזותית רק ב-Linux/Xvfb** (גופן DejaVu Sans). ב-macOS ייעשה שימוש ב-Helvetica Neue; מומלץ לבדוק פעם אחת את היישור והגופנים על מסך Retina.
- `pluginval` הורץ רק על VST3 של Linux. ב-Mac יש להריץ אותו על ה-VST3 ועל ה-AU, וגם `auval -v aumu Sh01 Cdsp`.
- דורש JUCE 8.0.18-security (מורד אוטומטית דרך FetchContent). לבנייה לא־מקוונת אפשר `-DSH101_JUCE_SOURCE_DIR=/path/to/JUCE`.
