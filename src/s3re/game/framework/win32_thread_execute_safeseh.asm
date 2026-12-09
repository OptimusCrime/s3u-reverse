; Registers the frame handler of Win32::CThread::Execute's replacement
; (win32_thread_execute.cpp) as a safe exception handler of s3re.dll.
; s3re.dll has a SafeSEH table (all its objects are SafeSEH-compatible), and
; Windows calls only the handlers that table lists; the compiler lists its
; own handlers, but a hand-written one can only be listed by MASM's .SAFESEH.
; Assembled with /safeseh (src/s3re/CMakeLists.txt).

.386
.model flat

EXTERN _Win32_CThread_Execute_FrameHandler:PROC
.SAFESEH _Win32_CThread_Execute_FrameHandler

END
