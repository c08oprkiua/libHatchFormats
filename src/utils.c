#include "utils.h"
#include <stdlib.h>
#include <string.h>

#ifdef LIBHFMTS_HAS_ZLIB
#include "zlib.h"
#endif

const uint64_t buffer_size = (1 << 14);
const int zlib_compression_level = -1; //Z_DEFAULT_COMPRESSION


size_t corrected_fwrite(void *a1, size_t a2, size_t a3, FILE *a4){
    return fwrite(a1, a2, a3, a4);
}

char * read_headered_string(void *p_str, FILE *p_file){
    uint8_t name_len = 0;

    fread(&name_len, sizeof(uint8_t), 1, p_file);
    if (name_len > 0){
        p_str = malloc((name_len + 1) * sizeof(char));
        fread(p_str, sizeof(char), name_len, p_file);
    }

    return p_str;
}

char * write_headered_string(void *p_str, FILE *p_file){
    uint8_t name_len = strlen(p_str);

    fwrite(&name_len, sizeof(uint8_t), 1, p_file);
    if (name_len > 0){
        fwrite(p_str, sizeof(char), name_len, p_file);
    }

    return p_str;
}

size_t read_zlib_data(CompressionResults *p_this){
#ifdef LIBHFMTS_HAS_ZLIB
    if(p_this->uncompressed_data == NULL && p_this->uncompressed_size > 0){
        p_this->uncompressed_data = malloc(p_this->uncompressed_size);
    }

    z_stream zlib_filestream;
	zlib_filestream.zalloc = Z_NULL;
	zlib_filestream.zfree = Z_NULL;
	zlib_filestream.opaque = Z_NULL;

	uint64_t read_written_bytes = 0;

	zlib_filestream.next_in = (Bytef*)p_this->compressed_data;
	zlib_filestream.avail_in = (int)p_this->compressed_size;

	zlib_filestream.next_out = (Bytef*)p_this->uncompressed_data;
	zlib_filestream.avail_out = (int)p_this->uncompressed_size;

	inflateInit(&zlib_filestream);
	inflate(&zlib_filestream, Z_NO_FLUSH);
	inflateEnd(&zlib_filestream);

	return zlib_filestream.total_out;
#else
    ERROR("WARNING: LibHatchFormats not compiled with zlib; skipping reading of zlib data\n");
    return fseek(p_file, *p_compressed, SEEK_CUR);
#endif
}

size_t write_zlib_data(CompressionResults *p_this){
#ifdef LIBHFMTS_HAS_ZLIB
    //assert(p_uncompressed != NULL && p_uncompressed_size > 0);

    z_stream zlib_filestream;
	zlib_filestream.zalloc = Z_NULL;
	zlib_filestream.zfree = Z_NULL;
	zlib_filestream.opaque = Z_NULL;
    zlib_filestream.next_in = (Bytef*)p_this->uncompressed_data;
    zlib_filestream.avail_in = (int)p_this->uncompressed_size;

    //TODO: configure this compression level?
    deflateInit(&zlib_filestream, zlib_compression_level);

    FILE *compressed_file = tmpfile();
	Bytef *deflate_buffer = (Bytef *) malloc(sizeof(Bytef) * buffer_size);

	do {
		zlib_filestream.avail_out = buffer_size;
		zlib_filestream.next_out = deflate_buffer;

		int ret = deflate(&zlib_filestream, Z_FINISH);
		if (ret == Z_STREAM_ERROR) {
		    ERROR("Zlib compression failed!\n");
            fclose(compressed_file);
			deflateEnd(&zlib_filestream);
			return 0;
		}

        uint64_t write_amt = buffer_size - zlib_filestream.avail_out;
        fwrite(deflate_buffer, write_amt, 1, compressed_file);
	} while (zlib_filestream.avail_out == 0);

	free(deflate_buffer);
    deflateEnd(&zlib_filestream);

    fseek(compressed_file, 0, SEEK_END);
    p_this->compressed_size = ftell(compressed_file);
    fseek(compressed_file, 0, SEEK_SET);

    p_this->compressed_data = malloc(p_this->compressed_size);
    fread(p_this->compressed_data, sizeof(uint8_t), p_this->compressed_size, compressed_file);

    fclose(compressed_file);

    return p_this->compressed_size;

#else
    ERROR("WARNING: LibHatchFormats not compiled with zlib; skipping compressing zlib data\n");
    p_compressed = p_uncompressed;
    return p_uncompressed_size;
#endif
}
