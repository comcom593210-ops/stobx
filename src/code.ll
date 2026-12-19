; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

@gstr = private unnamed_addr constant [54 x i8] c"stobx runtime panic: integer multiplication overflow\0A\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"

; Function Attrs: sspstrong
define i32 @g(i32 %a, i32 %b) #0 {
entry:
  %b.addr = alloca i32, align 4
  %a.addr = alloca i32, align 4
  store i32 %a, ptr %a.addr, align 4
  store i32 %b, ptr %b.addr, align 4
  %loadtmp = load i32, ptr %a.addr, align 4
  %loadtmp1 = load i32, ptr %b.addr, align 4
  %mul.ov.res = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp, i32 %loadtmp1)
  %mul.val = extractvalue { i32, i1 } %mul.ov.res, 0
  %mul.ov.flag = extractvalue { i32, i1 } %mul.ov.res, 1
  br i1 %mul.ov.flag, label %mul.ov.fail, label %mul.ov.ok

mul.ov.fail:                                      ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 53)
  call void @abort() #3
  unreachable

mul.ov.ok:                                        ; preds = %entry
  ret i32 %mul.val

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %g = alloca i32, align 4
  %calltmp = call i32 @g(i32 6, i32 6)
  store i32 %calltmp, ptr %g, align 4
  %loadtmp = load i32, ptr %g, align 4
  %s.sext = sext i32 %loadtmp to i64
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext)
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.smul.with.overflow.i32(i32, i32) #2

declare i64 @write(i32, ptr, i64)

declare void @abort()

declare void @free(ptr)

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
