#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <conio.h> // Required for _getch() keyboard arrow detection on Windows

// Screen / Canvas dimensions
#define WIDTH 80
#define HEIGHT 22
#define MAX_SHAPES 100
#define BG_CHAR '_'

// ANSI color escape sequences
const char* ansi_colors[] = {
    "\033[0m",  // 0: Reset (Default)
    "\033[31m", // 1: Red
    "\033[32m", // 2: Green
    "\033[33m", // 3: Yellow
    "\033[34m", // 4: Blue
    "\033[35m", // 5: Magenta
    "\033[36m", // 6: Cyan
    "\033[37m"  // 7: White
};

const char* color_names[] = {
    "Default",
    "Red",
    "Green",
    "Yellow",
    "Blue",
    "Magenta",
    "Cyan",
    "White"
};

// Shape Types
typedef enum {
    SHAPE_LINE = 1,
    SHAPE_RECTANGLE,
    SHAPE_CIRCLE,
    SHAPE_TRIANGLE
} ShapeType;

// Structures for shape parameters
typedef struct {
    int x1, y1;
    int x2, y2;
    int has_arrowhead; // 0: standard line, 1: line with arrowhead
} LineParams;

typedef struct {
    int x, y; // Top-left corner
    int w, h; // Width and height
} RectParams;

typedef struct {
    int cx, cy; // Center
    int r;      // Radius
} CircleParams;

typedef struct {
    int x1, y1;
    int x2, y2;
    int x3, y3;
} TriParams;

// Unified Shape structure
typedef struct {
    int id;
    ShapeType type;
    char draw_char;
    int color; // 0 to 7
    int active;
    union {
        LineParams line;
        RectParams rect;
        CircleParams circle;
        TriParams tri;
    } data;
} Shape;

// Global variables
Shape shapes[MAX_SHAPES];
int shape_count = 0;
int next_id = 1;
char canvas[HEIGHT][WIDTH];
int color_canvas[HEIGHT][WIDTH]; // Stores color indices (0-7) for each cell

// --- Drawing Helpers & Algorithms ---

// Safe point-plotting with boundary check
void draw_point(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], int x, int y, char ch, int color) {
    if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
        canvas[y][x] = ch;
        color_canvas[y][x] = color;
    }
}

// Bresenham's Line Drawing Algorithm
void draw_line(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], int x1, int y1, int x2, int y2, char ch, int color) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        draw_point(canvas, color_canvas, x1, y1, ch, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

// Vector-based Arrowhead Drawing at (x2, y2) pointing from (x1, y1)
void draw_arrowhead(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], int x1, int y1, int x2, int y2, char ch, int color) {
    double dx = x2 - x1;
    double dy = y2 - y1;
    double len = sqrt(dx * dx + dy * dy);
    if (len < 2.0) return; // Vector too short to form an arrowhead

    // Unit direction vector
    double ux = dx / len;
    double uy = dy / len;

    // Go back from (x2, y2) to find the arrow base
    double arrow_len = 3.0;
    double bx = x2 - arrow_len * ux;
    double by = y2 - arrow_len * uy;

    // Perpendicular vectors
    double px = -uy;
    double py = ux;

    // Left and right corners of arrowhead
    double arrow_width = 2.0;
    int lx = (int)round(bx + arrow_width * px);
    int ly = (int)round(by + arrow_width * py);
    int rx = (int)round(bx - arrow_width * px);
    int ry = (int)round(by - arrow_width * py);

    // Draw lines from tip (x2, y2) to the corners
    draw_line(canvas, color_canvas, x2, y2, lx, ly, ch, color);
    draw_line(canvas, color_canvas, x2, y2, rx, ry, ch, color);
}

// Outline Rectangle Drawing
void draw_rect(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], int x, int y, int w, int h, char ch, int color) {
    if (w <= 0 || h <= 0) return;
    // Draw horizontal borders
    for (int i = 0; i < w; i++) {
        draw_point(canvas, color_canvas, x + i, y, ch, color);         // Top border
        draw_point(canvas, color_canvas, x + i, y + h - 1, ch, color); // Bottom border
    }
    // Draw vertical borders
    for (int i = 0; i < h; i++) {
        draw_point(canvas, color_canvas, x, y + i, ch, color);         // Left border
        draw_point(canvas, color_canvas, x + w - 1, y + i, ch, color); // Right border
    }
}

// Midpoint (Bresenham's) Circle Drawing Algorithm
void draw_circle(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], int cx, int cy, int r, char ch, int color) {
    if (r < 0) return;
    if (r == 0) {
        draw_point(canvas, color_canvas, cx, cy, ch, color);
        return;
    }

    int x = 0;
    int y = r;
    int d = 3 - 2 * r;

    // Plot initial 8 octant points
    draw_point(canvas, color_canvas, cx + x, cy + y, ch, color);
    draw_point(canvas, color_canvas, cx - x, cy + y, ch, color);
    draw_point(canvas, color_canvas, cx + x, cy - y, ch, color);
    draw_point(canvas, color_canvas, cx - x, cy - y, ch, color);
    draw_point(canvas, color_canvas, cx + y, cy + x, ch, color);
    draw_point(canvas, color_canvas, cx - y, cy + x, ch, color);
    draw_point(canvas, color_canvas, cx + y, cy - x, ch, color);
    draw_point(canvas, color_canvas, cx - y, cy - x, ch, color);

    while (y >= x) {
        x++;
        if (d > 0) {
            y--;
            d = d + 4 * (x - y) + 10;
        } else {
            d = d + 4 * x + 6;
        }
        draw_point(canvas, color_canvas, cx + x, cy + y, ch, color);
        draw_point(canvas, color_canvas, cx - x, cy + y, ch, color);
        draw_point(canvas, color_canvas, cx + x, cy - y, ch, color);
        draw_point(canvas, color_canvas, cx - x, cy - y, ch, color);
        draw_point(canvas, color_canvas, cx + y, cy + x, ch, color);
        draw_point(canvas, color_canvas, cx - y, cy + x, ch, color);
        draw_point(canvas, color_canvas, cx + y, cy - x, ch, color);
        draw_point(canvas, color_canvas, cx - y, cy - x, ch, color);
    }
}

// Triangle Drawing (connecting three points with lines)
void draw_triangle(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], int x1, int y1, int x2, int y2, int x3, int y3, char ch, int color) {
    draw_line(canvas, color_canvas, x1, y1, x2, y2, ch, color);
    draw_line(canvas, color_canvas, x2, y2, x3, y3, ch, color);
    draw_line(canvas, color_canvas, x3, y3, x1, y1, ch, color);
}

// --- Canvas Management ---

// Clears the canvas and colors to default background states
void clear_canvas(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH]) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            canvas[y][x] = BG_CHAR;
            color_canvas[y][x] = 0; // Default color index
        }
    }
}

// Re-renders the entire canvas from the active shapes list
void render_canvas(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH], Shape shape_list[], int count) {
    clear_canvas(canvas, color_canvas);
    for (int i = 0; i < count; i++) {
        if (!shape_list[i].active) continue;

        char ch = shape_list[i].draw_char;
        int color = shape_list[i].color;

        switch (shape_list[i].type) {
            case SHAPE_LINE:
                draw_line(canvas, color_canvas, shape_list[i].data.line.x1, shape_list[i].data.line.y1,
                          shape_list[i].data.line.x2, shape_list[i].data.line.y2, ch, color);
                if (shape_list[i].data.line.has_arrowhead) {
                    draw_arrowhead(canvas, color_canvas, shape_list[i].data.line.x1, shape_list[i].data.line.y1,
                                   shape_list[i].data.line.x2, shape_list[i].data.line.y2, ch, color);
                }
                break;
            case SHAPE_RECTANGLE:
                draw_rect(canvas, color_canvas, shape_list[i].data.rect.x, shape_list[i].data.rect.y,
                          shape_list[i].data.rect.w, shape_list[i].data.rect.h, ch, color);
                break;
            case SHAPE_CIRCLE:
                draw_circle(canvas, color_canvas, shape_list[i].data.circle.cx, shape_list[i].data.circle.cy,
                            shape_list[i].data.circle.r, ch, color);
                break;
            case SHAPE_TRIANGLE:
                draw_triangle(canvas, color_canvas, shape_list[i].data.tri.x1, shape_list[i].data.tri.y1,
                              shape_list[i].data.tri.x2, shape_list[i].data.tri.y2,
                              shape_list[i].data.tri.x3, shape_list[i].data.tri.y3, ch, color);
                break;
        }
    }
}

// Displays the canvas on screen with column and row numbers + ANSI colors
void display_canvas(char canvas[HEIGHT][WIDTH], int color_canvas[HEIGHT][WIDTH]) {
    // Print column coordinate labels (10s place)
    printf("   ");
    for (int x = 0; x < WIDTH; x++) {
        if (x % 10 == 0) {
            printf("%d", x / 10);
        } else {
            printf(" ");
        }
    }
    printf("\n");

    // Print column coordinate labels (1s place)
    printf("   ");
    for (int x = 0; x < WIDTH; x++) {
        printf("%d", x % 10);
    }
    printf("\n");

    // Top border
    printf("  +");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("+\n");

    // Render each row
    for (int y = 0; y < HEIGHT; y++) {
        printf("%2d|", y);
        int current_active_color = 0; // State tracking to avoid redundant ANSI code printing
        for (int x = 0; x < WIDTH; x++) {
            int cell_color = color_canvas[y][x];
            if (cell_color != current_active_color) {
                printf("%s", ansi_colors[cell_color]);
                current_active_color = cell_color;
            }
            putchar(canvas[y][x]);
        }
        if (current_active_color != 0) {
            printf("%s", ansi_colors[0]); // Reset to default style at row end
        }
        printf("|\n");
    }

    // Bottom border
    printf("  +");
    for (int x = 0; x < WIDTH; x++) printf("-");
    printf("+\n");
}

// --- Safe Input Routines ---

// Reads an integer from console and validates it fits in [min_val, max_val]
int get_int(const char* prompt, int min_val, int max_val) {
    int val;
    char buffer[128];
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            continue;
        }
        if (buffer[0] == '\n') continue;

        char* endptr;
        long parsed = strtol(buffer, &endptr, 10);

        // Verify it was a valid integer within bounds
        if (endptr != buffer && (*endptr == '\n' || *endptr == '\0')) {
            if (parsed >= min_val && parsed <= max_val) {
                val = (int)parsed;
                return val;
            }
        }
        printf("Error: Input must be a valid integer between %d and %d.\n", min_val, max_val);
    }
}

// Reads a single character, with a fallback default value
char get_char(const char* prompt, char default_char) {
    char buffer[128];
    printf("%s (default '%c'): ", prompt, default_char);
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return default_char;
    }
    int len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
        len--;
    }
    if (len == 0) {
        return default_char;
    }
    return buffer[0];
}

// --- Shape Operations ---

// Prints details of a specific shape
void print_shape_details(Shape* s) {
    char* type_str = "";
    switch (s->type) {
        case SHAPE_LINE:      type_str = s->data.line.has_arrowhead ? "Arrow Line" : "Line"; break;
        case SHAPE_RECTANGLE: type_str = "Rectangle"; break;
        case SHAPE_CIRCLE:    type_str = "Circle"; break;
        case SHAPE_TRIANGLE:  type_str = "Triangle"; break;
    }

    printf("ID: %d | Type: %-10s | Char: '%c' | Color: %-8s | Details: ",
           s->id, type_str, s->draw_char, color_names[s->color]);

    switch (s->type) {
        case SHAPE_LINE:
            printf("[(%d, %d) -> (%d, %d)]\n", s->data.line.x1, s->data.line.y1,
                                                 s->data.line.x2, s->data.line.y2);
            break;
        case SHAPE_RECTANGLE:
            printf("[Top-Left: (%d, %d), Size: %dx%d]\n", s->data.rect.x, s->data.rect.y,
                                                          s->data.rect.w, s->data.rect.h);
            break;
        case SHAPE_CIRCLE:
            printf("[Center: (%d, %d), Radius: %d]\n", s->data.circle.cx, s->data.circle.cy,
                                                       s->data.circle.r);
            break;
        case SHAPE_TRIANGLE:
            printf("[P1: (%d, %d), P2: (%d, %d), P3: (%d, %d)]\n", s->data.tri.x1, s->data.tri.y1,
                                                                   s->data.tri.x2, s->data.tri.y2,
                                                                   s->data.tri.x3, s->data.tri.y3);
            break;
    }
}

// Displays all active shapes in the document
void display_shapes_list() {
    int active_found = 0;
    printf("\n=== Active Shapes List ===\n");
    for (int i = 0; i < shape_count; i++) {
        if (shapes[i].active) {
            print_shape_details(&shapes[i]);
            active_found++;
        }
    }
    if (active_found == 0) {
        printf("(No shapes drawn yet)\n");
    }
    printf("==========================\n\n");
}

// --- Interactive Selection Helpers ---

// Interactive Menu Navigation using Keyboard Arrow Keys
int select_option_interactive(const char* menu_title, const char* options[], int count) {
    int selected = 0;
    while (1) {
        // Position cursor at top left (flicker-free redraw)
        printf("\033[H");
        
        display_canvas(canvas, color_canvas);
        display_shapes_list();

        printf("------------- %s -------------\n", menu_title);
        for (int i = 0; i < count; i++) {
            if (i == selected) {
                // Display bright green pointer arrow for highlighted choice
                printf(" \033[1;32m-->\033[0m %s\n", options[i]);
            } else {
                printf("     %s\n", options[i]);
            }
        }
        printf("------------------------------------------\n");
        printf("Use UP/DOWN arrow keys to navigate, ENTER to select.\n");
        printf("\033[J"); // Clear leftover lines below the menu

        int ch = _getch();
        if (ch == 0 || ch == 224) {
            // Read next byte for arrow code
            ch = _getch();
            if (ch == 72) { // Up arrow
                selected = (selected - 1 + count) % count;
            } else if (ch == 80) { // Down arrow
                selected = (selected + 1) % count;
            }
        } else if (ch == 13 || ch == 10) { // Enter key
            return selected;
        }
    }
}

// Interactive Active Shape Selection using Keyboard Arrow Keys
int select_shape_interactive(const char* action_verb) {
    int active_count = 0;
    for (int i = 0; i < shape_count; i++) {
        if (shapes[i].active) active_count++;
    }
    if (active_count == 0) {
        printf("\033[H");
        display_canvas(canvas, color_canvas);
        display_shapes_list();
        printf("Error: No active shapes available to %s.\n", action_verb);
        printf("Press any key to return...");
        _getch();
        return -1;
    }

    // Allocate indices map
    int* active_indices = malloc(sizeof(int) * active_count);
    int idx = 0;
    for (int i = 0; i < shape_count; i++) {
        if (shapes[i].active) {
            active_indices[idx++] = i;
        }
    }

    int selected = 0;
    while (1) {
        printf("\033[H");
        display_canvas(canvas, color_canvas);

        printf("\n=== Highlight Shape to %s ===\n", action_verb);
        for (int i = 0; i < active_count; i++) {
            int shape_idx = active_indices[i];
            if (i == selected) {
                printf(" \033[1;32m-->\033[0m ");
                print_shape_details(&shapes[shape_idx]);
            } else {
                printf("     ");
                print_shape_details(&shapes[shape_idx]);
            }
        }
        printf("=============================\n");
        printf("Use UP/DOWN arrow keys to navigate, ENTER to select, ESC to cancel.\n");
        printf("\033[J"); // Clear lower leftovers

        int ch = _getch();
        if (ch == 0 || ch == 224) {
            ch = _getch();
            if (ch == 72) { // Up
                selected = (selected - 1 + active_count) % active_count;
            } else if (ch == 80) { // Down
                selected = (selected + 1) % active_count;
            }
        } else if (ch == 13 || ch == 10) { // Enter
            int final_choice = active_indices[selected];
            free(active_indices);
            return final_choice;
        } else if (ch == 27) { // ESC
            free(active_indices);
            return -1;
        }
    }
}

// Prompts user to input parameters for a specific shape type
void input_shape_params(ShapeType type, Shape* s) {
    s->type = type;
    s->draw_char = get_char("Enter drawing character", '*');
    
    // Choose color interactively via arrow keys
    const char* color_options[] = {
        "Default (White)",
        "Red",
        "Green",
        "Yellow",
        "Blue",
        "Magenta",
        "Cyan",
        "White (Bright)"
    };
    s->color = select_option_interactive("Select Color", color_options, 8);
    
    // Clear screen to receive coordinates
    printf("\033[H\033[J");
    display_canvas(canvas, color_canvas);

    switch (type) {
        case SHAPE_LINE:
            printf("--- Line parameters ---\n");
            s->data.line.x1 = get_int("Start X coordinate (0-79): ", 0, WIDTH - 1);
            s->data.line.y1 = get_int("Start Y coordinate (0-21): ", 0, HEIGHT - 1);
            s->data.line.x2 = get_int("End X coordinate (0-79): ", 0, WIDTH - 1);
            s->data.line.y2 = get_int("End Y coordinate (0-21): ", 0, HEIGHT - 1);
            s->data.line.has_arrowhead = get_int("Add Arrowhead at the end? (0: No, 1: Yes): ", 0, 1);
            break;
        case SHAPE_RECTANGLE:
            printf("--- Rectangle parameters ---\n");
            s->data.rect.x = get_int("Top-left X coordinate (0-79): ", 0, WIDTH - 1);
            s->data.rect.y = get_int("Top-left Y coordinate (0-21): ", 0, HEIGHT - 1);
            s->data.rect.w = get_int("Width (1-80): ", 1, WIDTH);
            s->data.rect.h = get_int("Height (1-22): ", 1, HEIGHT);
            break;
        case SHAPE_CIRCLE:
            printf("--- Circle parameters ---\n");
            s->data.circle.cx = get_int("Center X coordinate (0-79): ", 0, WIDTH - 1);
            s->data.circle.cy = get_int("Center Y coordinate (0-21): ", 0, HEIGHT - 1);
            s->data.circle.r = get_int("Radius (0-40): ", 0, 40);
            break;
        case SHAPE_TRIANGLE:
            printf("--- Triangle parameters ---\n");
            s->data.tri.x1 = get_int("Point 1 X (0-79): ", 0, WIDTH - 1);
            s->data.tri.y1 = get_int("Point 1 Y (0-21): ", 0, HEIGHT - 1);
            s->data.tri.x2 = get_int("Point 2 X (0-79): ", 0, WIDTH - 1);
            s->data.tri.y2 = get_int("Point 2 Y (0-21): ", 0, HEIGHT - 1);
            s->data.tri.x3 = get_int("Point 3 X (0-79): ", 0, WIDTH - 1);
            s->data.tri.y3 = get_int("Point 3 Y (0-21): ", 0, HEIGHT - 1);
            break;
    }
}

// Adds a shape to the canvas
void add_shape(ShapeType type) {
    if (shape_count >= MAX_SHAPES) {
        printf("Error: Maximum shape limit reached!\n");
        return;
    }

    Shape new_shape;
    new_shape.id = next_id++;
    new_shape.active = 1;
    
    input_shape_params(type, &new_shape);
    
    shapes[shape_count++] = new_shape;
    printf("\nShape added successfully with ID: %d!\n", new_shape.id);
    printf("Press any key to continue...");
    _getch();
}

// Deletes a shape from the list
void delete_shape() {
    int choice_idx = select_shape_interactive("delete");
    if (choice_idx == -1) {
        printf("\nDeletion cancelled.\n");
        printf("Press any key to continue...");
        _getch();
        return;
    }

    shapes[choice_idx].active = 0;
    printf("\nShape ID %d deleted successfully!\n", shapes[choice_idx].id);
    printf("Press any key to continue...");
    _getch();
}

// Modifies properties of a shape
void modify_shape() {
    int choice_idx = select_shape_interactive("modify");
    if (choice_idx == -1) {
        printf("\nModification cancelled.\n");
        printf("Press any key to continue...");
        _getch();
        return;
    }

    printf("\nCurrently modifying:\n");
    print_shape_details(&shapes[choice_idx]);
    
    // Re-prompt coordinates, color and character for this shape
    input_shape_params(shapes[choice_idx].type, &shapes[choice_idx]);
    printf("\nShape ID %d modified successfully!\n", shapes[choice_idx].id);
    printf("Press any key to continue...");
    _getch();
}

// --- Main Menu System ---

int main() {
    // Clear screen completely once at start
    printf("\033[H\033[J");

    clear_canvas(canvas, color_canvas);

    const char* menu_options[] = {
        "Add Line (or Arrow)",
        "Add Rectangle",
        "Add Circle",
        "Add Triangle",
        "Modify Shape",
        "Delete Shape",
        "Clear All Shapes",
        "Exit Program"
    };

    while (1) {
        // Redraw canvas with all active shapes
        render_canvas(canvas, color_canvas, shapes, shape_count);
        
        // Select operation using arrow keys
        int choice = select_option_interactive("Operation Menu", menu_options, 8);
        
        // Process menu choice (index is 0-based)
        switch (choice) {
            case 0: // Add Line
                add_shape(SHAPE_LINE);
                break;
            case 1: // Add Rectangle
                add_shape(SHAPE_RECTANGLE);
                break;
            case 2: // Add Circle
                add_shape(SHAPE_CIRCLE);
                break;
            case 3: // Add Triangle
                add_shape(SHAPE_TRIANGLE);
                break;
            case 4: // Modify Shape
                modify_shape();
                break;
            case 5: // Delete Shape
                delete_shape();
                break;
            case 6: // Clear All
                for (int i = 0; i < shape_count; i++) {
                    shapes[i].active = 0;
                }
                printf("\nAll shapes cleared.\n");
                printf("Press any key to continue...");
                _getch();
                break;
            case 7: // Exit
                printf("\033[H\033[J");
                printf("Exiting 2D Graphics Editor. Goodbye!\n");
                return 0;
            default:
                break;
        }
    }
    return 0;
}
