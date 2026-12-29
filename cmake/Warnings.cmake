# Warnings for our own targets only; third-party code is left alone.
function(gea_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        if(GEA_WERROR)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        # `VkFoo info{VK_STRUCTURE_TYPE_FOO};` leaves the other members zero on purpose.
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wno-missing-field-initializers)
        if(GEA_WERROR)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
