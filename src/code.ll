; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

; Function Attrs: sspstrong
declare i32 @abs(i32) #0

; Function Attrs: sspstrong
define i32 @safeHelper() #0 {
entry:
  %calltmp = call i32 @abs(i32 -9)
  ret i32 %calltmp

ret.dead:                                         ; No predecessors!
  unreachable
}

declare void @free(ptr)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
