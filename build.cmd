@echo off
setlocal
pushd "%~dp0"
if not exist bin mkdir bin
call tools\build_imgui.cmd static || exit /b 1
rc.exe /nologo /fo bin\version.res src\version.rc || exit /b 1
cl /nologo /utf-8 /std:c++17 /EHsc /Isrc /Fobin\test.obj /Febin\test.exe test_drag.cpp || exit /b 1
bin\test.exe || exit /b 1
cl /nologo /utf-8 /std:c++17 /EHsc /Fobin\binding.obj /Febin\binding.exe test_binding.cpp || exit /b 1
bin\binding.exe || exit /b 1
cl /nologo /utf-8 /std:c++17 /EHsc /Fobin\camera.obj /Febin\camera.exe test_camera.cpp || exit /b 1
bin\camera.exe || exit /b 1
cl /nologo /utf-8 /std:c++17 /EHsc /Fobin\guard.obj /Febin\guard.exe test_guard.cpp || exit /b 1
bin\guard.exe || exit /b 1
cl.exe /nologo /utf-8 /O1 /Oi /Gy /Gw /MT /LD /EHsc /std:c++17 /bigobj /W2 /DEIEM_FORMAT3_RUNTIME=1 /DEIEM_STATIC_RUNTIME=1 /Ideps\minhook_lib\include /DEIEM_ANIMATION_ACL /Ideps\acl\includes /Ideps\rtm\includes /Fobin\entry.obj src\eiem_resource_entry.cpp bin\version.res deps\minhook_lib\lib\libMinHook.x64.lib /Febin\eff.dll /link /DLL /OPT:REF /OPT:ICF /INCREMENTAL:NO /NODEFAULTLIB:MSVCRT bcrypt.lib user32.lib
exit /b %errorlevel%
