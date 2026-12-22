# Opcoes de compilacao do codigo do ES3. Nao usamos "fast-math": ele permitiria ao compilador
# remover as verificacoes de NaN/infinito das quais a estabilidade do motor depende.
function(es3_apply_flags target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8 /permissive- /Zc:__cplusplus /MP
            /wd4100    # parametro nao usado
            /wd4244 /wd4267   # conversoes numericas intencionais do DSP
            /wd4305 /wd4127 /wd4324
            $<$<CONFIG:Release>:/O2 /Oi /Gy>)
        target_compile_definitions(${target} PRIVATE _USE_MATH_DEFINES NOMINMAX _CRT_SECURE_NO_WARNINGS)
        if(ES3_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter
            -fno-math-errno -fno-trapping-math $<$<CONFIG:Release>:-O3>)
        if(ES3_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
