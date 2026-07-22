# WorldsAway Transcript Converter

A lightweight, standalone C program designed to convert raw text transcripts from Fujitsu's **WorldsAway** virtual world log files into MediaWiki-compliant HTML markup with client-styled CSS speech balloons and avatar color pairings.

---

## Features

- **MediaWiki Ready**: Outputs pre-escaped HTML (`&lt;p&gt;`, `&lt;span&gt;`, etc.) ready for insertion into MediaWiki pages.
- **Dynamic Avatar Color Allocation**: Automatically assigns unique colorpairs (`wacolorpair1` through `wacolorpair34`) to distinct speakers in the chat log using a Least Recently Used (LRU) recycling strategy when color slots exceed capacity.
- **Authenticity**: Matches the original WorldsAway text color pairs.
- **Self-Avatar Highlighting**: Optional command-line parameter to specify your avatar's name (`self`), highlighting your speech with the unique `wacolorpairavatarself` styling.
- **System & Event Recognition**: Automatically formats locale changes (`Entering Locale:`), URL announcements (`Open URL:`), population updates (`The current population is`), ESP messages (`<...>`), and system broadcasts (`<system>`).
- **Help Option**: Includes `-h` and `--help` flags to quickly view usage guidelines and examples.
- **Zero Dependencies**: Standard C runtime only. Compiles cleanly on Linux (CachyOS, Arch, Ubuntu, etc.), macOS, or Windows (GCC/Clang/MSVC).

---

## Building / Compilation

To compile the C source code on **CachyOS** (or any Linux distribution with `gcc` or `clang`):

```bash
# Using GCC
gcc -O2 wa_transcript.c -o wa_transcript

# Or using Clang
clang -O2 wa_transcript.c -o wa_transcript
```

---

## Usage

`wa_transcript` reads input from standard input (`stdin`) and writes formatted markup to standard output (`stdout`).

### Command Syntax

```bash
wa_transcript [-h|--help]
wa_transcript [AVATAR_NAME] < transcript.txt > output.txt
```

### Options

| Parameter | Description |
| :--- | :--- |
| `-h`, `--help` | Display command usage, flag documentation, and examples. |
| `AVATAR_NAME` | *(Optional)* The exact name of the original avatar who was the main person speaking (for example, if you save your own chat messages, you could use this to highlight your own spoken text). Spoken lines matching this name will receive the dedicated `wacolorpairavatarself` CSS class. |

### Examples

**1. View command-line help:**
```bash
./wa_transcript -h
# or
./wa_transcript --help
```

**2. Basic conversion without self-avatar highlighting:**
```bash
./wa_transcript < session_log.txt > wiki_markup.txt
```

**3. Specifying your avatar name:**
```bash
./wa_transcript "Phineas" < session_log.txt > wiki_markup.txt
```

**4. Piping log text directly:**
```bash
cat raw_chat.txt | ./wa_transcript "Phineas" > wiki_markup.txt
```

---

## Setting Up MediaWiki Template & CSS

To display the rendered chat log on MediaWiki with full WorldsAway styling, you must upload the template stylesheet included in this repository to your wiki using MediaWiki's **Extension:TemplateStyles**.

### Step 1: Install / Verify TemplateStyles
Ensure that the [Extension:TemplateStyles](https://www.mediawiki.org/wiki/Extension:TemplateStyles) extension is installed and enabled on your MediaWiki instance.

### Step 2: Create the CSS Template Page
1. In MediaWiki, create a new page titled:
   ```text
   Template:WorldsAway/transcript.css
   ```
2. Set the content model of this page to **Sanitized CSS** (if prompted).
3. Copy and paste the contents of `transcript.css` into this page and save it.

### Step 3: Posting Output to MediaWiki
When you run `wa_transcript`, copy the generated text and paste it directly into your MediaWiki page editor. The top line automatically references your stylesheet template:
```html
<templatestyles src="Template:WorldsAway/transcript.css" />
```
This loads the CSS rules inline and renders the log matching the WorldsAway client balloon style.

---

## TODO

- **Info/System Balloon awareness**: Right now, we detect text in a saved transcript with the <system> prefix and assign it either an info balloon (green) or a system balloon (red) class depending on what it would've originally looked like in WorldsAway. At this time, not all of these things are supported. For example, avatar Tell Me About's (TMA's) are meant to be info balloons but don't get picked up that way because there's no simple way to identify them as they were all custom typically. Some instances are supported but this needs to be extended.
- **List Present Avatars**: It would be nice to count how many unique avatars participate in the transcript and place this list at the top of the file. It doesn't need to be given CSS styling, it'd just be an interesting way to surface more data to be presented to people before they read the transcript
- **Font**: If there's a way to utilise the original WorldsAway font to make it even more authentic, that would be great.
