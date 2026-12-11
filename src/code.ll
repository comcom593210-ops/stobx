; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"

; Function Attrs: sspstrong
declare i32 @abs(i32) #0

define i32 @main() #1 {
entry:
  %a = alloca i32, align 4
  %calltmp = call i32 @abs(i32 -42)
  store i32 %calltmp, ptr %a, align 4
  %loadtmp = load i32, ptr %a, align 4
  %s.sext = sext i32 %loadtmp to i64
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext)
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
