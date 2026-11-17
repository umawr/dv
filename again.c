#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_library/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_library/stb_image_write.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_library/stb_truetype.h"

int print_img(unsigned char *font_data);
unsigned char * read_ttf(FILE *font_file);
int copy_file(long text_file_size, FILE *file_pointer);
long find_file_size(FILE *file_pointer);

int main()
{
  FILE *file_pointer = fopen("again.txt", "rb");
  long text_file_size = find_file_size(file_pointer);
  copy_file(text_file_size, file_pointer);
  FILE *font_file = fopen("arialfont.ttf", "rb");
  unsigned char * font_data = read_ttf(font_file);
  print_img(font_data);
  return 0;
}

long find_file_size(FILE *file_pointer)
{
  if (file_pointer == NULL)
  {
    printf("Error in reading .txt file\n");
    return EXIT_FAILURE;
  }
  fseek(file_pointer, 0, SEEK_END);
  long text_file_size = ftell(file_pointer);
  rewind(file_pointer);
  return text_file_size;
}

int copy_file(long text_file_size, FILE *file_pointer)
{
  char *text_array = malloc(text_file_size + 1);
  if (text_array == NULL)
  {
    printf("Memory allocation failed for text\n");
    fclose(file_pointer);
    return EXIT_FAILURE;
  }
  size_t text_read = fread(text_array, sizeof(char), text_file_size, file_pointer);
  fclose(file_pointer);
  return 0;
}

unsigned char * read_ttf(FILE *font_file)
{
  if (!font_file)
  {
    printf("Could not open the font file\n");
    return NULL;
  }
  fseek(font_file, 0, SEEK_END);
  long font_file_size = ftell(font_file);
  rewind(font_file);
  printf("size of arialfont.ttf in bytes %ld\n", font_file_size);
  unsigned char *font_data = malloc(font_file_size);
  if (font_data == NULL)
  {
    printf("Memory allocation failed for font\n");
    fclose(font_file);
    return NULL;
  }
  size_t got = fread(font_data, sizeof(char), font_file_size, font_file);
  // fread needs the buffer font_data to already exist in RAM when it rads the .ttf file into  memory
  fclose(font_file);
  return font_data;
}

int print_img(unsigned char *font_data)
{
    stbtt_fontinfo font;
    stbtt_InitFont(&font, font_data, stbtt_GetFontOffsetForIndex(font_data, 0));

    char letters[] = "ozymandias";
    int letter_count = strlen(letters);

    int canvas_width  = 900; // final image size
    int canvas_height = 300;
    int cell_width    = canvas_width / letter_count; // width of each letter box
    int cell_height   = canvas_height; // height of each letter box

    unsigned char *canvas = malloc(canvas_width * canvas_height); // white bg image
    for (int i = 0; i < canvas_width * \ canvas_height; i++)
        canvas[i] = 255;

    float shared_scale  = 1e9f;
    int   lowest_point  = 1000000000;
    int   highest_point = -1000000000;

    for (int letter_index = 0; letter_index < letter_count; letter_index++)
    {
        int box_left, box_bottom, box_right, box_top;//left, bottom, right, top edges of the current letter's box in font units
        stbtt_GetCodepointBox(&font, letters[letter_index],
                              &box_left, &box_bottom, &box_right, &box_top);

        // biggest multipier at which this letter fits the cell width and height with 10% margin
        float scale_to_fit_width  = (cell_width  * 0.9f) / (box_right - box_left);
        float scale_to_fit_height = (cell_height * 0.9f) / (box_top - box_bottom);
        float scale_for_this_letter = // smallest of the above two 
            (scale_to_fit_width < scale_to_fit_height) ? scale_to_fit_width : scale_to_fit_height;

        if (scale_for_this_letter < shared_scale) shared_scale = scale_for_this_letter; // ?? no idea

        if (box_bottom < lowest_point)  lowest_point  = box_bottom; 
        if (box_top    > highest_point) highest_point = box_top;
    }

    float row_height = (highest_point - lowest_point) * shared_scale; // total pixel height from the lowest to the highest point of the row
    int   baseline_row = (int)((canvas_height - row_height) / 2 + highest_point * shared_scale);

    for (int letter_index = 0; letter_index < letter_count; letter_index++)
    {
        int glyph_width, glyph_height, glyph_x_offset, glyph_y_offset;
        unsigned char *glyph_pixels = stbtt_GetCodepointBitmap(
            &font, shared_scale, shared_scale, letters[letter_index],
            &glyph_width, &glyph_height, &glyph_x_offset, &glyph_y_offset);

        int paste_left = letter_index * cell_width + (cell_width - glyph_width) / 2;
        int paste_top  = baseline_row + glyph_y_offset;

        for (int glyph_row = 0; glyph_row < glyph_height; glyph_row++)
            for (int glyph_col = 0; glyph_col < glyph_width; glyph_col++)
            {
                int canvas_col = paste_left + glyph_col;
                int canvas_row = paste_top  + glyph_row;

                if (canvas_col < 0 || canvas_col >= canvas_width ||
                    canvas_row < 0 || canvas_row >= canvas_height)
                    continue;

                canvas[canvas_row * canvas_width + canvas_col] =
                    255 - glyph_pixels[glyph_row * glyph_width + glyph_col];
            }

        stbtt_FreeBitmap(glyph_pixels, NULL);
    }

    if (!stbi_write_png("output.png", canvas_width, canvas_height, 1, canvas, canvas_width))
        printf("PNG write FAILED\n");
    else
        printf("Saved output.png (%d x %d)\n", canvas_width, canvas_height);

    free(canvas);
    free(font_data);
    return 0;
}
