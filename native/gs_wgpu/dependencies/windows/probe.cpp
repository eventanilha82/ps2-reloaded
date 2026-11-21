// SPDX-License-Identifier: GPL-3.0-or-later
// Own literal API checks on the original static libraries; no GS/device/guest.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <array>
#include <vector>
#include <stdexcept>
#include <zlib.h>
#include <png.h>
#include <jpeglib.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <zstd.h>
#include <webp/encode.h>
#include <webp/decode.h>
#include <directx/d3d12.h>
#include <directx/d3dx12_property_format_table.h>
namespace {
unsigned checks=0;
void require(bool value, const char* message) { ++checks; if(!value) throw std::runtime_error(message); }
void compression() {
    std::array<unsigned char,1024> source{}, restored{};
    for(unsigned i=0;i<source.size();++i) source[i]=static_cast<unsigned char>((i*13)^(i>>2));
    std::vector<unsigned char> z(compressBound(source.size())); uLongf bytes=static_cast<uLongf>(z.size());
    require(compress2(z.data(),&bytes,source.data(),source.size(),9)==Z_OK,"zlib compression");
    uLongf length=restored.size();
    require(uncompress(restored.data(),&length,z.data(),bytes)==Z_OK && length==source.size() && restored==source,"zlib literal roundtrip");
    z.resize(ZSTD_compressBound(source.size())); const auto saved=ZSTD_compress(z.data(),z.size(),source.data(),source.size(),3);
    require(!ZSTD_isError(saved),"zstd compression"); restored.fill(0);
    const auto decoded=ZSTD_decompress(restored.data(),restored.size(),z.data(),saved);
    require(!ZSTD_isError(decoded) && decoded==source.size() && restored==source,"zstd literal roundtrip");
}
constexpr std::array<unsigned char,8> pixels{12,34,56,255,201,33,18,255};
void png_image_check() {
    png_image image{}; image.version=PNG_IMAGE_VERSION;image.width=2;image.height=1;image.format=PNG_FORMAT_RGBA;
    png_alloc_size_t bytes=0;
    require(png_image_write_to_memory(&image,nullptr,&bytes,0,pixels.data(),0,nullptr)!=0,"PNG sizing");
    std::vector<unsigned char> encoded(bytes);
    require(png_image_write_to_memory(&image,encoded.data(),&bytes,0,pixels.data(),0,nullptr)!=0,"PNG encode");
    png_image decoded{}; decoded.version=PNG_IMAGE_VERSION;
    require(png_image_begin_read_from_memory(&decoded,encoded.data(),bytes)!=0,"PNG decode header");
    decoded.format=PNG_FORMAT_RGBA; std::array<unsigned char,8> output{};
    require(decoded.width==2 && decoded.height==1 && png_image_finish_read(&decoded,nullptr,output.data(),0,nullptr)!=0 && output==pixels,"PNG exact RGBA roundtrip");
    png_image_free(&decoded); png_image_free(&image);
}
void jpeg_image_check() {
    jpeg_error_mgr error{}; jpeg_compress_struct encoder{};encoder.err=jpeg_std_error(&error);
    jpeg_create_compress(&encoder); unsigned char* memory=nullptr;unsigned long bytes=0;
    jpeg_mem_dest(&encoder,&memory,&bytes);encoder.image_width=8;encoder.image_height=8;encoder.input_components=1;encoder.in_color_space=JCS_GRAYSCALE;
    jpeg_set_defaults(&encoder);jpeg_set_quality(&encoder,100,TRUE);jpeg_start_compress(&encoder,TRUE);
    std::array<unsigned char,8> row{};row.fill(128);
    while(encoder.next_scanline<encoder.image_height) { JSAMPROW p=row.data();require(jpeg_write_scanlines(&encoder,&p,1)==1,"JPEG row encode"); }
    jpeg_finish_compress(&encoder);jpeg_destroy_compress(&encoder);
    jpeg_decompress_struct decoder{};decoder.err=jpeg_std_error(&error);jpeg_create_decompress(&decoder);jpeg_mem_src(&decoder,memory,bytes);
    require(jpeg_read_header(&decoder,TRUE)==JPEG_HEADER_OK,"JPEG header");
    require(jpeg_start_decompress(&decoder) && decoder.output_width==8 && decoder.output_height==8 && decoder.output_components==1,"JPEG dimensions");
    while(decoder.output_scanline<decoder.output_height) { row.fill(0);JSAMPROW p=row.data();require(jpeg_read_scanlines(&decoder,&p,1)==1,"JPEG row decode");for(auto v:row) require(v==128,"JPEG constant-gray literal"); }
    require(jpeg_finish_decompress(&decoder)!=0,"JPEG finish");jpeg_destroy_decompress(&decoder);std::free(memory);
}
void webp_image_check() {
    unsigned char* encoded=nullptr;const auto bytes=WebPEncodeLosslessRGBA(pixels.data(),2,1,8,&encoded);
    require(bytes>0 && encoded,"WebP encode");int width=0,height=0;auto* decoded=WebPDecodeRGBA(encoded,bytes,&width,&height);
    require(decoded && width==2 && height==1 && std::memcmp(decoded,pixels.data(),pixels.size())==0,"WebP exact RGBA roundtrip");
    WebPFree(decoded);WebPFree(encoded);
}
}
int main() {
    try {
        compression();png_image_check();jpeg_image_check();webp_image_check();
        FT_Library font=nullptr;require(FT_Init_FreeType(&font)==0,"FreeType init");int major=0,minor=0,patch=0;FT_Library_Version(font,&major,&minor,&patch);
        require(major==2 && minor==14 && patch==3,"FreeType actual version");require(FT_Done_FreeType(font)==0,"FreeType teardown");
        require(D3D12_PROPERTY_LAYOUT_FORMAT_TABLE::GetBitsPerUnit(DXGI_FORMAT_R8G8B8A8_UNORM)==32,"DirectX RGBA layout");
        require(D3D12_PROPERTY_LAYOUT_FORMAT_TABLE::GetBitsPerDepth(DXGI_FORMAT_D32_FLOAT_S8X24_UINT)==32,"DirectX depth bits");
        require(D3D12_PROPERTY_LAYOUT_FORMAT_TABLE::GetBitsPerStencil(DXGI_FORMAT_D32_FLOAT_S8X24_UINT)==8,"DirectX stencil bits");
        require(std::memcmp(&IID_ID3D12Device,&__uuidof(ID3D12Device),sizeof(GUID))==0,"DirectX GUID library");
        require(LIBJPEG_TURBO_VERSION_NUMBER==3002000,"JPEG header version and checked ABI");
        require(std::strcmp(zlibVersion(),"1.3.2")==0 && png_access_version_number()==10658 && ZSTD_versionNumber()==10507 && WebPGetDecoderVersion()==0x010600,"actual codec versions");
        std::printf("{\"format\":1,\"passed\":true,\"checks\":%u,\"static_dependency_groups\":7,\"zlib\":\"%s\",\"PNG\":%lu,\"zstd\":%u,\"WebP\":%d,\"FreeType\":\"%d.%d.%d\",\"GS_or_guest_CPU_started\":false}\n",checks,zlibVersion(),static_cast<unsigned long>(png_access_version_number()),ZSTD_versionNumber(),WebPGetDecoderVersion(),major,minor,patch);
        return 0;
    } catch(const std::exception& e) { std::fprintf(stderr,"DEPENDENCY_PROBE_FAILED: %s\n",e.what());return 1; }
}
