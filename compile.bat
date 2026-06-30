@echo off

::set dirFinalShader="C:\Users\Main\Desktop\Dev\Projects\VulkanEngine\VulkanEngine\DtVault\Shaders"
set ShaderPos=.\shaders\
set ShaderDir=.\build\Debug\shaders\
set WorldPos=.\worldGen\
set WorldDir=.\build\Debug\worldGen\
set AssetsPos=.\assets\
set AssetsDir=.\build\Debug\assets\

echo --shaders build
set /p userInput="Do you want to continue? (Y/N): "
if /i "%userInput%"=="Y" (
		::SHADER
	::compute shader
	for /f %%s in ('dir /b %ShaderPos%\*.comp') do (
		C:\VulkanSDK\1.3.268.0\Bin\glslc.exe %ShaderPos%\%%s  -o %ShaderPos%\%%s.spv
	)
	::vertex shader
	for /f %%s in ('dir /b %ShaderPos%\*.vert') do (
		C:\VulkanSDK\1.3.268.0\Bin\glslc.exe %ShaderPos%\%%s  -o %ShaderPos%\%%s.spv
	)
	::fragment shader
	for /f %%s in ('dir /b %ShaderPos%\*.frag') do (
		C:\VulkanSDK\1.3.268.0\Bin\glslc.exe %ShaderPos%\%%s  -o %ShaderPos%\%%s.spv
	)

	::send to debug
	rmdir /s /q %ShaderDir%
	xcopy /s %ShaderPos% %ShaderDir%
)

echo
echo --worldGen build
set /p userInput="Do you want to continue? (Y/N): "
if /i "%userInput%"=="Y" (
	::general shader
	for /f %%s in ('dir /b %WorldPos%\*.comp') do (
		C:\VulkanSDK\1.3.268.0\Bin\glslc.exe %WorldPos%\%%s  -o %WorldPos%\%%s.spv
	)
	::worldGen shader
	for /d %%d in ("%WorldPos%\*") do (
		echo %%d
		for %%s in ("%%d\*.comp") do (
			C:\VulkanSDK\1.3.268.0\Bin\glslc.exe %%s -o %%s.spv
		)
	)

	::send to debug
	rmdir /s /q %WorldDir%
	xcopy /s %WorldPos% %WorldDir%
)

echo  
echo --assets build
set /p userInput="Do you want to continue? (Y/N): "
if /i "%userInput%"=="Y" (
		::ASSETS
	rmdir /s /q %AssetsDir%
	xcopy /s %AssetsPos% %AssetsDir%
)