"""Own GLSL-to-SPIR-V check through the same dynamic C API as the native GS."""
import ctypes as c
from pathlib import Path
import resource
import sys


def main():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    compiler = c.CDLL(str(Path(sys.argv[1]).resolve(strict=True)))
    for name in ('compiler_initialize', 'compiler_release', 'compile_options_initialize',
                 'compile_options_release', 'compile_options_set_source_language',
                 'compile_options_set_generate_debug_info', 'compile_options_set_optimization_level',
                 'compile_options_set_target_env', 'compile_into_spv', 'result_release',
                 'result_get_length', 'result_get_num_warnings', 'result_get_bytes',
                 'result_get_error_message', 'result_get_compilation_status'):
        getattr(compiler, 'shaderc_' + name)
    def api(name, result, *arguments):
        function = getattr(compiler, 'shaderc_' + name)
        function.restype = result
        function.argtypes = arguments
        return function
    initialize = api('compiler_initialize', c.c_void_p)
    release = api('compiler_release', None, c.c_void_p)
    options_init = api('compile_options_initialize', c.c_void_p)
    options_release = api('compile_options_release', None, c.c_void_p)
    source_language = api('compile_options_set_source_language', None, c.c_void_p, c.c_int)
    optimize = api('compile_options_set_optimization_level', None, c.c_void_p, c.c_int)
    target_env = api('compile_options_set_target_env', None, c.c_void_p, c.c_int, c.c_uint32)
    compile_shader = api('compile_into_spv', c.c_void_p, c.c_void_p, c.c_char_p, c.c_size_t,
                         c.c_int, c.c_char_p, c.c_char_p, c.c_void_p)
    status = api('result_get_compilation_status', c.c_int, c.c_void_p)
    error = api('result_get_error_message', c.c_char_p, c.c_void_p)
    size = api('result_get_length', c.c_size_t, c.c_void_p)
    data = api('result_get_bytes', c.c_void_p, c.c_void_p)
    result_release = api('result_release', None, c.c_void_p)
    handle = initialize()
    options = options_init()
    if not handle or not options:
        raise RuntimeError('Original Shaderc initialization failed')
    result = None
    try:
        source_language(options, 0)  # GLSL, as selected by the original GS.
        optimize(options, 2)  # Performance.
        target_env(options, 0, 0)  # Vulkan default target, matching the GS.
        source = b'#version 450\nvoid main(){gl_Position=vec4(0.0,0.0,0.0,1.0);}\n'
        result = compile_shader(handle, source, len(source), 0, b'own.glsl', b'main', options)
        if not result or status(result) != 0:
            raise RuntimeError(error(result).decode() if result else 'Null shader result')
        length = size(result)
        if not 20 <= length <= 65536 or length % 4 or c.string_at(data(result), 4) != b'\x03\x02\x23\x07':
            raise RuntimeError('Original compiler did not produce a SPIR-V module')
        print(f'PASS original shaderc CAPI, own GLSL, SPIR-V bytes={length}')
    finally:
        if result:
            result_release(result)
        options_release(options)
        release(handle)


if __name__ == '__main__':
    main()
