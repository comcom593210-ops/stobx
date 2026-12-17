; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

@gstr = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.1 = private unnamed_addr constant [51 x i8] c"stobx runtime panic: integer subtraction overflow\0A\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"

; Function Attrs: sspstrong
define i32 @abb(i32 %a, i32 %b) #0 {
entry:
  %b.addr = alloca i32, align 4
  %a.addr = alloca i32, align 4
  store i32 %a, ptr %a.addr, align 4
  store i32 %b, ptr %b.addr, align 4
  %loadtmp = load i32, ptr %a.addr, align 4
  %loadtmp1 = load i32, ptr %b.addr, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp, i32 %loadtmp1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %entry
  ret i32 %add.val

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i32 @f(i32 %abb) #0 {
entry:
  %abb.addr = alloca i32, align 4
  store i32 %abb, ptr %abb.addr, align 4
  %loadtmp = load i32, ptr %abb.addr, align 4
  %sgt = icmp sgt i32 %loadtmp, 20000
  br i1 %sgt, label %if.then, label %if.end

if.then:                                          ; preds = %entry
  ret i32 5000

if.end:                                           ; preds = %ret.dead, %entry
  ret i32 0

ret.dead:                                         ; No predecessors!
  br label %if.end

ret.dead1:                                        ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i32 @m(i32 %fl, i32 %pe) #0 {
entry:
  %n = alloca i32, align 4
  %k = alloca i32, align 4
  %h = alloca i32, align 4
  %pe.addr = alloca i32, align 4
  %fl.addr = alloca i32, align 4
  store i32 %fl, ptr %fl.addr, align 4
  store i32 %pe, ptr %pe.addr, align 4
  %loadtmp = load i32, ptr %fl.addr, align 4
  %loadtmp1 = load i32, ptr %pe.addr, align 4
  %calltmp = call i32 @abb(i32 %loadtmp, i32 %loadtmp1)
  store i32 %calltmp, ptr %h, align 4
  %loadtmp2 = load i32, ptr %h, align 4
  %calltmp3 = call i32 @f(i32 %loadtmp2)
  store i32 %calltmp3, ptr %k, align 4
  %loadtmp4 = load i32, ptr %h, align 4
  %loadtmp5 = load i32, ptr %k, align 4
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp4, i32 %loadtmp5)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

sub.ov.fail:                                      ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr.1, i64 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %entry
  store i32 %sub.val, ptr %n, align 4
  %loadtmp6 = load i32, ptr %n, align 4
  ret i32 %loadtmp6

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %x = alloca i32, align 4
  %calltmp = call i32 @m(i32 700, i32 2000)
  store i32 %calltmp, ptr %x, align 4
  %loadtmp = load i32, ptr %x, align 4
  %s.sext = sext i32 %loadtmp to i64
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext)
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.sadd.with.overflow.i32(i32, i32) #2

declare i64 @write(i32, ptr, i64)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.ssub.with.overflow.i32(i32, i32) #2

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
