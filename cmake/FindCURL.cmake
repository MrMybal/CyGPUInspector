# The host builds curl before the SDK's find_package(CURL REQUIRED).
if(TARGET CURL::libcurl)
    set(CURL_FOUND TRUE)
else()
    include("${CMAKE_ROOT}/Modules/FindCURL.cmake")
endif()
