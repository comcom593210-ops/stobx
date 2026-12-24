; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-gnu"

@gstr = private unnamed_addr constant [54 x i8] c"stobx runtime panic: integer multiplication overflow\0A\00"
@gstr.1 = private unnamed_addr constant [51 x i8] c"stobx runtime panic: integer subtraction overflow\0A\00"
@gstr.2 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.3 = private unnamed_addr constant [68 x i8] c"stobx runtime panic: division/remainder by zero or signed overflow\0A\00"
@gstr.4 = private unnamed_addr constant [34 x i8] c"=== Stobx Guess Game (1..100) ===\00"
@gstr.5 = private unnamed_addr constant [1 x i8] zeroinitializer
@fmt.str = private constant [4 x i8] c"%s\0A\00"
@gstr.6 = private unnamed_addr constant [18 x i8] c"Enter your guess:\00"
@gstr.7 = private unnamed_addr constant [12 x i8] c"WIN! Tries:\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"
@gstr.8 = private unnamed_addr constant [21 x i8] c"Too low! Try higher.\00"
@gstr.9 = private unnamed_addr constant [21 x i8] c"Too high! Try lower.\00"

; Function Attrs: sspstrong
declare i32 @getchar() #0

; Function Attrs: sspstrong
declare i32 @rand() #0

; Function Attrs: sspstrong
define i64 @read_num() #0 {
entry:
  %c = alloca i32, align 4
  %got = alloca i1, align 1
  %n = alloca i64, align 8
  store i64 0, ptr %n, align 8
  store i1 false, ptr %got, align 1
  br label %while.cond

while.cond:                                       ; preds = %if.end5, %entry
  br i1 true, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %calltmp = call i32 @getchar()
  store i32 %calltmp, ptr %c, align 4
  %loadtmp = load i32, ptr %c, align 4
  %slt = icmp slt i32 %loadtmp, 0
  br i1 %slt, label %if.then, label %if.end

while.exit:                                       ; preds = %while.cond
  %loadtmp17 = load i64, ptr %n, align 8
  ret i64 %loadtmp17

if.then:                                          ; preds = %while.body
  ret i64 -1

if.end:                                           ; preds = %ret.dead, %while.body
  %loadtmp1 = load i32, ptr %c, align 4
  %eq = icmp eq i32 %loadtmp1, 10
  br i1 %eq, label %lor.end, label %lor.rhs

ret.dead:                                         ; No predecessors!
  br label %if.end

lor.rhs:                                          ; preds = %if.end
  %loadtmp2 = load i32, ptr %c, align 4
  %eq3 = icmp eq i32 %loadtmp2, 13
  br label %lor.end

lor.end:                                          ; preds = %lor.rhs, %if.end
  %lor.val = phi i1 [ true, %if.end ], [ %eq3, %lor.rhs ]
  br i1 %lor.val, label %if.then4, label %if.else

if.then4:                                         ; preds = %lor.end
  %loadtmp6 = load i1, ptr %got, align 1
  br i1 %loadtmp6, label %if.then7, label %if.end8

if.else:                                          ; preds = %lor.end
  %loadtmp11 = load i32, ptr %c, align 4
  %sge = icmp sge i32 %loadtmp11, 48
  br i1 %sge, label %land.rhs, label %land.end

if.end5:                                          ; preds = %if.end14, %if.end8
  br label %while.cond

if.then7:                                         ; preds = %if.then4
  %loadtmp9 = load i64, ptr %n, align 8
  ret i64 %loadtmp9

if.end8:                                          ; preds = %ret.dead10, %if.then4
  br label %if.end5

ret.dead10:                                       ; No predecessors!
  br label %if.end8

land.rhs:                                         ; preds = %if.else
  %loadtmp12 = load i32, ptr %c, align 4
  %sle = icmp sle i32 %loadtmp12, 57
  br label %land.end

land.end:                                         ; preds = %land.rhs, %if.else
  %land.val = phi i1 [ false, %if.else ], [ %sle, %land.rhs ]
  br i1 %land.val, label %if.then13, label %if.end14

if.then13:                                        ; preds = %land.end
  %loadtmp15 = load i64, ptr %n, align 8
  %mul.ov.res = call { i64, i1 } @llvm.smul.with.overflow.i64(i64 %loadtmp15, i64 10)
  %mul.val = extractvalue { i64, i1 } %mul.ov.res, 0
  %mul.ov.flag = extractvalue { i64, i1 } %mul.ov.res, 1
  br i1 %mul.ov.flag, label %mul.ov.fail, label %mul.ov.ok

if.end14:                                         ; preds = %add.ov.ok, %land.end
  br label %if.end5

mul.ov.fail:                                      ; preds = %if.then13
  %0 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok:                                        ; preds = %if.then13
  %loadtmp16 = load i32, ptr %c, align 4
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp16, i32 48)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

sub.ov.fail:                                      ; preds = %mul.ov.ok
  %1 = call i32 @_write(i32 2, ptr @gstr.1, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %mul.ov.ok
  %sext = sext i32 %sub.val to i64
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %mul.val, i64 %sext)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %sub.ov.ok
  %2 = call i32 @_write(i32 2, ptr @gstr.2, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %sub.ov.ok
  store i64 %add.val, ptr %n, align 8
  store i1 true, ptr %got, align 1
  br label %if.end14

ret.dead18:                                       ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %g = alloca i64, align 8
  %tries = alloca i64, align 8
  %secret = alloca i64, align 8
  %calltmp = call i32 @rand()
  %sext = sext i32 %calltmp to i64
  %div.ismin = icmp eq i64 %sext, -9223372036854775808
  %div.ov = and i1 %div.ismin, false
  %div.bad = or i1 false, %div.ov
  br i1 %div.bad, label %div.fail, label %div.ok

div.fail:                                         ; preds = %entry
  %0 = call i32 @_write(i32 2, ptr @gstr.3, i32 67)
  call void @abort() #3
  unreachable

div.ok:                                           ; preds = %entry
  %srem = srem i64 %sext, 100
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %srem, i64 1)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %div.ok
  %1 = call i32 @_write(i32 2, ptr @gstr.2, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %div.ok
  store i64 %add.val, ptr %secret, align 8
  store i64 0, ptr %tries, align 8
  %2 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr @gstr.4)
  br label %while.cond

while.cond:                                       ; preds = %if.end11, %add.ov.ok
  br i1 true, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %3 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr @gstr.6)
  %calltmp1 = call i64 @read_num()
  store i64 %calltmp1, ptr %g, align 8
  %loadtmp = load i64, ptr %g, align 8
  %slt = icmp slt i64 %loadtmp, 0
  br i1 %slt, label %if.then, label %if.end

while.exit:                                       ; preds = %while.cond
  ret i32 0

if.then:                                          ; preds = %while.body
  ret i32 0

if.end:                                           ; preds = %ret.dead, %while.body
  %loadtmp2 = load i64, ptr %tries, align 8
  %add.ov.res3 = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp2, i64 1)
  %add.val4 = extractvalue { i64, i1 } %add.ov.res3, 0
  %add.ov.flag5 = extractvalue { i64, i1 } %add.ov.res3, 1
  br i1 %add.ov.flag5, label %add.ov.fail6, label %add.ov.ok7

ret.dead:                                         ; No predecessors!
  br label %if.end

add.ov.fail6:                                     ; preds = %if.end
  %4 = call i32 @_write(i32 2, ptr @gstr.2, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok7:                                       ; preds = %if.end
  store i64 %add.val4, ptr %tries, align 8
  %loadtmp8 = load i64, ptr %g, align 8
  %loadtmp9 = load i64, ptr %secret, align 8
  %eq = icmp eq i64 %loadtmp8, %loadtmp9
  br i1 %eq, label %if.then10, label %if.else

if.then10:                                        ; preds = %add.ov.ok7
  %5 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr @gstr.7)
  %loadtmp12 = load i64, ptr %tries, align 8
  %6 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %loadtmp12)
  ret i32 0

if.else:                                          ; preds = %add.ov.ok7
  %loadtmp14 = load i64, ptr %g, align 8
  %loadtmp15 = load i64, ptr %secret, align 8
  %slt16 = icmp slt i64 %loadtmp14, %loadtmp15
  br i1 %slt16, label %if.then17, label %if.else18

if.end11:                                         ; preds = %if.end19, %ret.dead13
  br label %while.cond

ret.dead13:                                       ; No predecessors!
  br label %if.end11

if.then17:                                        ; preds = %if.else
  %7 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr @gstr.8)
  br label %if.end19

if.else18:                                        ; preds = %if.else
  %8 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr @gstr.9)
  br label %if.end19

if.end19:                                         ; preds = %if.else18, %if.then17
  br label %if.end11

ret.dead20:                                       ; No predecessors!
  unreachable
}

declare void @free(ptr)

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.smul.with.overflow.i64(i64, i64) #2

declare i32 @_write(i32, ptr, i32)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.ssub.with.overflow.i32(i32, i32) #2

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.sadd.with.overflow.i64(i64, i64) #2

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
