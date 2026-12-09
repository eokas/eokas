@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set ELANG=e:\Cheelin\Projects\eokas\eokas\Modules\Runtime\Elang
set SRC=%ELANG%\Source
set OUT=%ELANG%\Binary\debug\rebuild
if not exist "%OUT%" mkdir "%OUT%"
cd /d "%OUT%"
cl /nologo /std:c++17 /EHsc /MT /W0 /utf-8 /O2 /FS ^
  /I "e:\Cheelin\Projects\eokas\eokas\Modules\Runtime" ^
  /I "e:\Cheelin\Projects\eokas\eokas\Modules\Runtime\Base\Source" ^
  /DEOKAS_ELANG_LIBRARY_DIR=\"e:/Cheelin/Projects/eokas/eokas/Modules/Runtime/Elang/Library\" ^
  "%SRC%\app\App.cpp" ^
  "%SRC%\compiler\Parser.cpp" ^
  "%SRC%\compiler\Scanner.cpp" ^
  "%SRC%\cpp\CppBackend.cpp" ^
  "%SRC%\cpp\CppCoder.cpp" ^
  "%SRC%\pkg\CxxMapper.cpp" ^
  "%SRC%\pkg\Package.cpp" ^
  "%SRC%\sema\SemaAnalyzer.cpp" ^
  "%SRC%\sema\SemaAnalyzerExprs.cpp" ^
  "%SRC%\sema\SemaAnalyzerStmts.cpp" ^
  "%SRC%\sema\SemaAnalyzerTypes.cpp" ^
  "%SRC%\sema\SemaBuiltins.cpp" ^
  "%SRC%\sema\SemaDiagnostics.cpp" ^
  "%SRC%\sema\SemaModule.cpp" ^
  "%SRC%\sema\SemaSatisfaction.cpp" ^
  "%SRC%\sema\SemaType.cpp" ^
  "%SRC%\sema\SemaTypeBuiltin.cpp" ^
  /Fe:eokas-new.exe ^
  /link /LIBPATH:"e:\Cheelin\Projects\eokas\eokas\Modules\Runtime\Base\Binary\debug" Base.lib
echo EXIT=%ERRORLEVEL%
