// mtpng.c -- reads a PNG file into a RenderWare image, through libpng 1.2.0
//
// Much of this, with the unused messages about .bmp files and folders, looks like it comes from a public converter between the
// two formats (guess: from the names; its source wasn't at hand).

#include "common.h"

// the colour types of a PNG file and libpng's version, with the names of libpng's png.h
#define PNG_LIBPNG_VER_STRING      "1.2.0"
#define PNG_COLOR_TYPE_GRAY        0
#define PNG_COLOR_TYPE_RGB         2
#define PNG_COLOR_TYPE_PALETTE     3
#define PNG_COLOR_TYPE_GRAY_ALPHA  4
#define PNG_COLOR_TYPE_RGB_ALPHA   6

static int png_skip_macbinary(png_structp png_ptr);
static void png_my_error(png_structp png_ptr, png_const_charp message);
static void png_my_warning(png_structp png_ptr, png_const_charp message);
static void init_row_callback(png_structp png_ptr, png_uint_32 width, png_uint_32 height);
static void row_callback(png_structp png_ptr, png_uint_32 row, int pass);
static void *png_read_data(png_structp png_ptr, png_bytep buf, png_size_t size);
static BOOL ImageAlloc(IMAGE *img);
static void ImageFree(IMAGE *img);

static void *fileH;
static IMAGE imagebuf;
static char wrn_mkdirfail[] =
        "WARNING: 出力先ディレクトリを作れません - %s\n           -> -%c オプション での出力先指定は無視されます\n";
static char err_ropenfail[] = "SKIPPED: 該当するファイルがありません - %s\n";
static char err_wopenfail[] = "SKIPPED: 出力ファイルを作成できません - %s\n";
static char err_outofmemory[] = "SKIPPED: 作業用メモリが確保できません - %s\n";
static char err_writeerr[] = "SKIPPED: 書き込みエラーが発生しました - %s\n";
static char err_readeof[] = "SKIPPED: ファイルが途中で切れています - %s\n";
static char err_readerr[] = "SKIPPED: 読み込みエラーが発生しました - %s\n";
static char err_not_a_bmp[] = "SKIPPED: bmp ファイルではありません - %s\n";
static char err_not_a_png[] = "SKIPPED: png ファイルではありません - %s\n";
static char err_broken_bmp[] = "SKIPPED: bmp ファイルが壊れています - %s\n";
static char err_16or32bpp[] = "SKIPPED: 16,32 bits/pixel の bmp ファイルは扱えません - %s\n";
static char err_1or2or16pal[] =
        "SKIPPED: 1,2,16 bits/pixel の palette をもつ png ファイルは扱えません - %s\n";
static char err_compressed[] = "SKIPPED: 無圧縮形式以外の bmp ファイルは扱えません - %s\n";
static IMAGE *img = &imagebuf;

/*
================
PNG_ReadImage

Reads a PNG file. Returns NULL if that fails, and leaves the file open then. Images with 1 or 2 bits for a grey pixel get 4
bits, those with 16 get 8. Palettes must have 4 or 8 bits
================
*/
RwImage *PNG_ReadImage(char *fname)
{
    RwImage *image;
    png_structp png_ptr;
    png_infop info_ptr;
    png_infop end_info;
    png_uint_32 width;
    png_uint_32 height;
    int bit_depth;
    int color_type;
    int i;
    RwFileFunctions *ff;

    ff = RwOsGetFileInterface();
    fileH = ff->rwfopen(fname, "r");
    if (!fileH) {
        return NULL;
    }

    png_ptr = png_create_read_struct(PNG_LIBPNG_VER_STRING, fname, png_my_error, png_my_warning);
    if (!png_ptr) {
        scePrintf(err_outofmemory, fname);
        return NULL;
    }

    info_ptr = png_create_info_struct(png_ptr);
    end_info = png_create_info_struct(png_ptr);
    if (!info_ptr || !end_info) {
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        scePrintf(err_outofmemory, fname);
        return NULL;
    }

    // the longjmp calls below and in png_skip_macbinary come back here
    if (setjmp(png_ptr->jmpbuf)) {
        png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);
        return NULL;
    }

    png_set_read_fn(png_ptr, fileH, png_read_data);

    png_set_sig_bytes(png_ptr, png_skip_macbinary(png_ptr));

    png_read_info(png_ptr, info_ptr);

    png_get_IHDR(png_ptr, info_ptr, &width, &height, &bit_depth, &color_type, NULL, NULL, NULL);

    img->topdown = TRUE;
    img->width = width;
    img->height = height;

    switch (color_type) {
    case PNG_COLOR_TYPE_RGB:
        img->mode = 0;
        img->alpha = FALSE;
        img->pixdepth = 24;
        img->palnum = 0;
        break;
    case PNG_COLOR_TYPE_RGB_ALPHA:
        img->mode = 1;
        img->alpha = TRUE;
        img->pixdepth = 32;
        img->palnum = 0;
        break;
    case PNG_COLOR_TYPE_GRAY:
        img->mode = 4;
        img->alpha = FALSE;
        switch (bit_depth) {
        case 2:
            img->pixdepth = 4;
            break;
        case 16:
            img->pixdepth = 8;
            break;
        default:
            img->pixdepth = bit_depth;
            break;
        }
        img->palnum = 1 << img->pixdepth;
        break;
    case PNG_COLOR_TYPE_GRAY_ALPHA:
        img->mode = 5;
        img->alpha = TRUE;
        switch (bit_depth) {
        case 2:
            img->pixdepth = 4;
            break;
        case 16:
            img->pixdepth = 8;
            break;
        default:
            img->pixdepth = bit_depth;
            break;
        }
        img->palnum = 1 << img->pixdepth;
        break;
    case PNG_COLOR_TYPE_PALETTE:
        img->alpha = FALSE;
        switch (bit_depth) {
        case 2:
            img->pixdepth = 4;
            break;
        case 16:
            img->pixdepth = 8;
            break;
        default:
            img->pixdepth = bit_depth;
            break;
        }
        switch (bit_depth) {
        case 4:
            img->mode = 3;
            break;
        case 8:
            img->mode = 2;
            break;
        default:
            scePrintf(err_1or2or16pal, fname);
            longjmp(png_ptr->jmpbuf, 1);
        }
        img->palnum = 1 << img->pixdepth;
        break;
    }

    // the same depths once more
    switch (color_type) {
    case PNG_COLOR_TYPE_RGB:
        img->pixdepth = 24;
        img->palnum = 0;
        break;
    case PNG_COLOR_TYPE_RGB_ALPHA:
        img->pixdepth = 32;
        img->palnum = 0;
        break;
    default:
        switch (bit_depth) {
        case 2:
            img->pixdepth = 4;
            break;
        case 16:
            img->pixdepth = 8;
            break;
        default:
            img->pixdepth = bit_depth;
            break;
        }
        img->palnum = 1 << img->pixdepth;
        break;
    }

    if (!ImageAlloc(img)) {
        scePrintf(err_outofmemory, fname);
        longjmp(png_ptr->jmpbuf, 1);
    }

    png_read_update_info(png_ptr, info_ptr);

    if (img->palnum > 0) {
        if (color_type == PNG_COLOR_TYPE_PALETTE) {
            png_colorp palette;
            int num_palette;
            PALETTE *pal;

            png_get_PLTE(png_ptr, info_ptr, &palette, &num_palette);
            if (num_palette > img->palnum) {
                num_palette = img->palnum;
            }
            // BUG: an entry of img->palette has 4 bytes and a png_color has 3, so the last quarter isn't cleared
            memset(img->palette, 0, img->palnum * sizeof(png_color));
            pal = img->palette;
            for (i = 0; i < num_palette; i++) {
                pal->red = palette->red;
                pal->blue = palette->blue;
                pal->green = palette->green;
                pal->alpha = 255;
                palette++;
                pal++;
            }
        } else {
            PALETTE *pal;
            png_colorp palette;
            png_colorp paletteH;
            int depth = bit_depth == 16 ? 8 : bit_depth;

            paletteH = palette = malloc(img->palnum * sizeof(png_color));
            png_build_grayscale_palette(depth, palette);

            pal = img->palette;
            for (i = 0; i < img->palnum; i++) {
                pal->red = palette->red;
                pal->blue = palette->blue;
                pal->green = palette->green;
                pal->alpha = 255;
                palette++;
                pal++;
            }
            free(paletteH);
        }
    }

    png_set_read_status_fn(png_ptr, row_callback);
    init_row_callback(png_ptr, img->width, img->height);

    png_read_image(png_ptr, img->rowptr);

    png_read_end(png_ptr, end_info);

    png_destroy_read_struct(&png_ptr, &info_ptr, &end_info);

    ff->rwfclose(fileH);

    // the block is the original's: the debug info has records at its first line and at its end
    {
        BYTE *pd;
        BYTE *ps;
        int depth;

        switch (img->pixdepth) {
        case 4:
            depth = 8;
            break;
        case 24:
            depth = 32;
            break;
        default:
            depth = img->pixdepth;
            break;
        }
        image = RwImageCreate(img->width, img->height, depth);

        RwImageAllocatePixels(image);

        pd = RwImageGetPixels(image);
        ps = img->bmpbits;

        // guess: only widths whose rows are full come out right, since the bytes that fill up a row are copied like pixels
        switch (img->pixdepth) {
        case 4:
            for (i = 0; i < img->imgbytes; i++) {
                *pd++ = *ps >> 4;
                *pd++ = *ps & 0xF;
                ps++;
            }
            image->depth = img->pixdepth;
            break;
        case 24:
            for (i = 0; i < img->imgbytes / 3; i++) {
                *pd++ = *ps++;
                *pd++ = *ps++;
                *pd++ = *ps++;
                *pd++ = 255;
            }
            break;
        default:
            memcpy(pd, ps, img->imgbytes);
            break;
        }

        if (img->palnum > 0) {
            RwRGBA *rgba = RwImageGetPalette(image);

            memcpy(rgba, img->palette, img->palnum * sizeof(RwRGBA));
        }
    }
    ImageFree(img);
    return image;
}

enum { PNG_BYTES_TO_CHECK = 8, MACBIN_SIZE = 128 };

/*
================
png_skip_macbinary

Looks for the signature of a PNG file at the start, or behind the 128 bytes that a Macintosh may put in front. Returns how
many bytes of it were read; without a signature, it goes back to PNG_ReadImage's setjmp
================
*/
static int png_skip_macbinary(png_structp png_ptr)
{
    png_byte buf[MACBIN_SIZE];
    png_bytep sig;

    png_read_data(png_ptr, buf, PNG_BYTES_TO_CHECK);
    if (!png_sig_cmp(buf, 0, PNG_BYTES_TO_CHECK)) {
        return PNG_BYTES_TO_CHECK;
    }
    png_read_data(png_ptr, buf, MACBIN_SIZE);
    sig = buf + MACBIN_SIZE - PNG_BYTES_TO_CHECK;
    if (!png_sig_cmp(sig, 0, PNG_BYTES_TO_CHECK)) {
        return PNG_BYTES_TO_CHECK;
    }
    scePrintf(err_not_a_png, png_get_error_ptr(png_ptr));
    longjmp(png_ptr->jmpbuf, 1);
}

/*
================
png_my_error

The call is what is left of a message that was switched off. libpng ends the reading itself after this
================
*/
static void png_my_error(png_structp png_ptr, png_const_charp message)
{
    png_get_error_ptr(png_ptr);
}

/*
================
png_my_warning

As png_my_error
================
*/
static void png_my_warning(png_structp png_ptr, png_const_charp message)
{
    png_get_error_ptr(png_ptr);
}

/*
================
init_row_callback

This and row_callback could show the progress
================
*/
static void init_row_callback(png_structp png_ptr, png_uint_32 width, png_uint_32 height)
{
}

/*
================
row_callback
================
*/
static void row_callback(png_structp png_ptr, png_uint_32 row, int pass)
{
}

/*
================
png_read_data

For libpng: reads from the open file
================
*/
static void *png_read_data(png_structp png_ptr, png_bytep buf, png_size_t size)
{
    RwFileFunctions *ff = RwOsGetFileInterface();

    ff->rwfread(buf, size, 1, fileH);
    return buf;
}

/*
================
ImageAlloc

Allocates the palette, the rows and the pixels of an image, whose size and depth are set already. Each row has a multiple of 4
bytes, and its last 4 are cleared. Returns FALSE if there is no memory
================
*/
static BOOL ImageAlloc(IMAGE *img)
{
    BYTE *bp;
    BYTE **rp;
    DWORD rb;
    int n;

    if (img->palnum > 0) {
        img->palette = malloc(img->palnum * sizeof(PALETTE));
        if (!img->palette) {
            return FALSE;
        }
    } else {
        img->palette = NULL;
    }
    if (img->alpha) {    // NOTE: both arms are the same
        img->rowbytes = ((DWORD) img->width * img->pixdepth + 31) / 32 * 4;
    } else {
        img->rowbytes = ((DWORD) img->width * img->pixdepth + 31) / 32 * 4;
    }
    img->imgbytes = img->rowbytes * img->height;

    img->rowptr = malloc(img->height * sizeof(BYTE *));
    img->bmpbits = malloc(img->imgbytes);

    if (!img->rowptr || !img->bmpbits) {
        ImageFree(img);
        return FALSE;
    }

    n = img->height;
    rp = img->rowptr;
    rb = img->rowbytes - 4;

    if (img->topdown) {
        bp = img->bmpbits;
        while (--n >= 0) {
            *rp++ = bp;
            bp += rb;
            *(DWORD *) bp = 0;
            bp += 4;
        }
    } else {
        bp = img->bmpbits + img->imgbytes;
        while (--n >= 0) {
            bp -= 4;
            *(DWORD *) bp = 0;
            bp -= rb;
            *rp++ = bp;
        }
    }
    return TRUE;
}

/*
================
ImageFree
================
*/
static void ImageFree(IMAGE *img)
{
    if (img->palette) {
        free(img->palette);
    }
    if (img->rowptr) {
        free(img->rowptr);
    }
    if (img->bmpbits) {
        free(img->bmpbits);
    }
}
