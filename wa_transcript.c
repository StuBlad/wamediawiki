#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE_LEN 4096
#define MAX_NAME_LEN 256
#define MAX_SPEAKER_SLOTS 256
#define MAXCOLORPAIR 34

typedef struct {
    char name[MAX_NAME_LEN];
    int colorpair;
    int last_used_line;
} Speaker;

static Speaker speakers[MAX_SPEAKER_SLOTS];
static int speaker_count = 0;
static int current_colorindex = 1;

// Print help message and usage instructions
static void print_help(const char *prog_name) {
    printf("WorldsAway Transcript to MediaWiki HTML/CSS Converter\n\n");
    printf("Usage:\n");
    printf("  %s [-h|--help]\n", prog_name);
    printf("  %s [AVATAR_NAME] < input_transcript.txt > output_wiki.txt\n\n", prog_name);
    printf("Description:\n");
    printf("  Reads a pre-prepared WorldsAway transcript from standard input (stdin)\n");
    printf("  and outputs formatted MediaWiki HTML markup to standard output (stdout).\n\n");
    printf("Options:\n");
    printf("  -h, --help    Show this help message and exit.\n");
    printf("  AVATAR_NAME   (Optional) Specifies the name of the avatar logged.\n");
    printf("                When present, lines spoken by this avatar will use the\n");
    printf("                'wacolorpairavatarself' CSS class.\n\n");
    printf("Examples:\n");
    printf("  # Process transcript without self avatar highlighting:\n");
    printf("  %s < transcript.txt > wiki.txt\n\n", prog_name);
    printf("  # Process transcript with self avatar highlighting:\n");
    printf("  %s \"Phineas\" < transcript.txt > wiki.txt\n\n", prog_name);
    printf("  # Pipe text directly:\n");
    printf("  cat transcript.txt | %s \"Phineas\" > wiki.txt\n", prog_name);
}

// Trim leading and trailing whitespace
static char *trim_whitespace(char *str) {
    char *end;
    while (isspace((unsigned char)*str)) str++;
    if (*str == 0) return str;
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return str;
}

// Escapes special characters into standard HTML entities for MediaWiki compatibility
static void print_escaped_line(const char *str) {
    while (*str) {
        switch (*str) {
            case '<':  fputs("&lt;", stdout); break;
            case '>':  fputs("&gt;", stdout); break;
            case '&':  fputs("&amp;", stdout); break;
            case '\'': fputs("&#039;", stdout); break;
            default:   putchar(*str); break;
        }
        str++;
    }
}

// Retrieves existing colorpair or assigns/recycles one based on LRU strategy
static int get_color_pair(const char *name, int line_num) {
    for (int i = 0; i < speaker_count; i++) {
        if (strcmp(speakers[i].name, name) == 0) {
            speakers[i].last_used_line = line_num;
            return speakers[i].colorpair;
        }
    }

    int assigned_pair = 0;
    current_colorindex++;

    if (current_colorindex > MAXCOLORPAIR) {
        int lru_index = 0;
        int min_line = line_num + 1;

        for (int i = 0; i < speaker_count; i++) {
            if (speakers[i].last_used_line < min_line) {
                min_line = speakers[i].last_used_line;
                lru_index = i;
            }
        }
        assigned_pair = speakers[lru_index].colorpair;
    } else {
        assigned_pair = current_colorindex;
    }

    if (speaker_count < MAX_SPEAKER_SLOTS) {
        strncpy(speakers[speaker_count].name, name, MAX_NAME_LEN - 1);
        speakers[speaker_count].name[MAX_NAME_LEN - 1] = '\0';
        speakers[speaker_count].colorpair = assigned_pair;
        speakers[speaker_count].last_used_line = line_num;
        speaker_count++;
    }

    return assigned_pair;
}

// Helper to wrap text with '[' and ']' if not already present
static const char *ensure_square_brackets(const char *text, char *buffer, size_t buf_size) {
    size_t len = strlen(text);
    int has_leading = (text[0] == '[');
    int has_trailing = (len > 0 && text[len - 1] == ']');

    if (!has_leading || !has_trailing) {
        snprintf(buffer, buf_size, "%s%s%s",
                 has_leading ? "" : "[",
                 text,
                 has_trailing ? "" : "]");
        return buffer;
    }
    return text;
}

int main(int argc, char *argv[]) {
    const char *self_name = "";

    // Parse command line arguments
    if (argc > 1) {
        if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
            print_help(argv[0]);
            return EXIT_SUCCESS;
        }
        self_name = argv[1];
    }

    char raw_line[MAX_LINE_LEN];
    char line_buf[MAX_LINE_LEN];
    int line_number = 0;

    // Output MediaWiki template header and wrapper tag
    puts("<templatestyles src=\"Template:WorldsAway/transcript.css\" />");
    puts("<div class=\"wabackground\">");

    while (fgets(raw_line, sizeof(raw_line), stdin)) {
        char *line = trim_whitespace(raw_line);
        if (*line == '\0') continue; // Skip blank lines

        line_number++;
        char type_buf[64] = {0};
        char fg_buf[64] = {0};

        // Strip leading '[' or '<system>' if present
        if (line[0] == '[' && strncmp(line + 1, "<system>", 8) == 0) {
            char *gt = strchr(line, '>');
            line = gt ? gt + 1 : line + 9;
            while (*line == ':' || isspace((unsigned char)*line)) line++;
        } else if (strncmp(line, "<system>", 8) == 0) {
            char *gt = strchr(line, '>');
            line = gt ? gt + 1 : line + 8;
            while (*line == ':' || isspace((unsigned char)*line)) line++;
        }

        if (strncmp(line, "Entering Locale", 15) == 0) {
            strcpy(type_buf, "waenteringlocale");
        } else if (strncmp(line, "ESP from", 8) == 0 || strncmp(line, "ESP to", 6) == 0) {
            strcpy(type_buf, "esp");

            // Format line to ensure it begins with '<' and ends with '>'
            size_t len = strlen(line);
            int has_leading = (line[0] == '<');
            int has_trailing = (len > 0 && line[len - 1] == '>');

            if (!has_leading || !has_trailing) {
                snprintf(line_buf, sizeof(line_buf), "%s%s%s",
                         has_leading ? "" : "<",
                         line,
                         has_trailing ? "" : ">");
                line = line_buf;
            }
        } else if (strstr(line, "Open URL:") != NULL || strstr(line, "The current population is") != NULL) {
            strcpy(type_buf, "wainfoballoon");
            line = (char *)ensure_square_brackets(line, line_buf, sizeof(line_buf));
        } else {
            char *colon = strchr(line, ':');
            if (colon && colon != line) {
                strcpy(type_buf, "spoken");

                size_t name_len = colon - line;
                char name[MAX_NAME_LEN] = {0};
                if (name_len >= MAX_NAME_LEN) name_len = MAX_NAME_LEN - 1;
                strncpy(name, line, name_len);
                char *trimmed_name = trim_whitespace(name);

                if (self_name[0] != '\0' && strcmp(trimmed_name, self_name) == 0) {
                    strcpy(fg_buf, " wacolorpairavatarself");
                } else {
                    int pair = get_color_pair(trimmed_name, line_number);
                    snprintf(fg_buf, sizeof(fg_buf), " wacolorpair%d", pair);
                }
            } else {
                strcpy(type_buf, "wasystemballoon");
                line = (char *)ensure_square_brackets(line, line_buf, sizeof(line_buf));
            }
        }

        // Output raw HTML tags and escape only inner content
        printf("<p><span class=\"%s%s\">", type_buf, fg_buf);
        print_escaped_line(line);
        puts("</span></p>");
    }

    puts("</div>");

    return EXIT_SUCCESS;
}
