; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Point = type { i32, i32 }
%Value = type { [1 x i64] }

@gstr = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@gstr.1 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"
@gstr.2 = private unnamed_addr constant [5 x i8] c"true\00"
@gstr.3 = private unnamed_addr constant [6 x i8] c"false\00"
@fmt.bool = private constant [4 x i8] c"%s\0A\00"
@fmt.char = private constant [4 x i8] c"%c\0A\00"
@gstr.4 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: array index out of bounds\0A\00"
@fmt.u64 = private constant [6 x i8] c"%llu\0A\00"

; Function Attrs: sspstrong
declare i32 @abs(i32) #0

; Function Attrs: sspstrong
define i32 @Point__sum(ptr %self) #0 {
entry:
  %self.addr = alloca ptr, align 8
  store ptr %self, ptr %self.addr, align 8
  %ptr.obj.load = load ptr, ptr %self.addr, align 8
  %ptr.isnull = icmp eq ptr %ptr.obj.load, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %entry
  %field.ptr = getelementptr inbounds %Point, ptr %ptr.obj.load, i32 0, i32 0
  %loadtmp = load i32, ptr %field.ptr, align 4
  %ptr.obj.load1 = load ptr, ptr %self.addr, align 8
  %ptr.isnull2 = icmp eq ptr %ptr.obj.load1, null
  br i1 %ptr.isnull2, label %ptr.null.fail3, label %ptr.null.ok4

ptr.null.fail3:                                   ; preds = %ptr.null.ok
  %1 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok4:                                     ; preds = %ptr.null.ok
  %field.ptr5 = getelementptr inbounds %Point, ptr %ptr.obj.load1, i32 0, i32 1
  %loadtmp6 = load i32, ptr %field.ptr5, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp, i32 %loadtmp6)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %ptr.null.ok4
  %2 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %ptr.null.ok4
  ret i32 %add.val

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %list.tmp = alloca { ptr, i64, i64 }, align 8
  %list = alloca { ptr, i64, i64 }, align 8
  %px = alloca ptr, align 8
  %x = alloca i32, align 4
  %arr.lit.tmp = alloca [3 x i32], align 4
  %arr = alloca [3 x i32], align 4
  %j = alloca i32, align 4
  %k = alloca i32, align 4
  %i = alloca i32, align 4
  %code = alloca i32, align 4
  %c = alloca i32, align 4
  %Value.lit = alloca %Value, align 8
  %v = alloca %Value, align 8
  %Point.lit = alloca %Point, align 8
  %p = alloca %Point, align 8
  %ch = alloca i8, align 1
  %flag = alloca i1, align 1
  %n = alloca i32, align 4
  store i32 -42, ptr %n, align 4
  store i1 true, ptr %flag, align 1
  store i8 83, ptr %ch, align 1
  %loadtmp = load i32, ptr %n, align 4
  %calltmp = call i32 @abs(i32 %loadtmp)
  %s.sext = sext i32 %calltmp to i64
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext)
  %loadtmp1 = load i1, ptr %flag, align 1
  %bool.str = select i1 %loadtmp1, ptr @gstr.2, ptr @gstr.3
  %1 = call i32 (ptr, ...) @printf(ptr @fmt.bool, ptr %bool.str)
  %loadtmp2 = load i8, ptr %ch, align 1
  %char.zext = zext i8 %loadtmp2 to i32
  %2 = call i32 (ptr, ...) @printf(ptr @fmt.char, i32 %char.zext)
  store %Point zeroinitializer, ptr %Point.lit, align 4
  %x.lit.ptr = getelementptr inbounds %Point, ptr %Point.lit, i32 0, i32 0
  store i32 10, ptr %x.lit.ptr, align 4
  %y.lit.ptr = getelementptr inbounds %Point, ptr %Point.lit, i32 0, i32 1
  store i32 15, ptr %y.lit.ptr, align 4
  %Point.lit.val = load %Point, ptr %Point.lit, align 4
  store %Point %Point.lit.val, ptr %p, align 4
  store %Value zeroinitializer, ptr %Value.lit, align 8
  store i32 99, ptr %Value.lit, align 4
  %Value.lit.val = load %Value, ptr %Value.lit, align 8
  store %Value %Value.lit.val, ptr %v, align 8
  %calltmp3 = call i32 @Point__sum(ptr %p)
  %s.sext4 = sext i32 %calltmp3 to i64
  %3 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext4)
  %loadtmp5 = load i32, ptr %v, align 4
  %s.sext6 = sext i32 %loadtmp5 to i64
  %4 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext6)
  %calltmp7 = call i64 @"identity__G_3:64:0:S:0:I::i64"(i64 77)
  %5 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %calltmp7)
  store i32 1, ptr %c, align 4
  %loadtmp8 = load i32, ptr %c, align 4
  %pat.path.eq = icmp eq i32 %loadtmp8, 0
  br i1 %pat.path.eq, label %match.arm.body, label %match.arm.skip

match.done:                                       ; preds = %match.arm.body12, %match.arm.body10, %match.arm.body
  %match.val = phi i32 [ 1, %match.arm.body ], [ 2, %match.arm.body10 ], [ 3, %match.arm.body12 ]
  store i32 %match.val, ptr %code, align 4
  %loadtmp14 = load i32, ptr %code, align 4
  %s.sext15 = sext i32 %loadtmp14 to i64
  %6 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext15)
  store i32 0, ptr %i, align 4
  br label %while.cond

match.arm.body:                                   ; preds = %entry
  br label %match.done

match.arm.skip:                                   ; preds = %entry
  %pat.path.eq9 = icmp eq i32 %loadtmp8, 1
  br i1 %pat.path.eq9, label %match.arm.body10, label %match.arm.skip11

match.arm.body10:                                 ; preds = %match.arm.skip
  br label %match.done

match.arm.skip11:                                 ; preds = %match.arm.skip
  br label %match.arm.body12

match.arm.body12:                                 ; preds = %match.arm.skip11
  br label %match.done

match.arm.skip13:                                 ; No predecessors!
  unreachable

while.cond:                                       ; preds = %add.ov.ok, %match.done
  %loadtmp16 = load i32, ptr %i, align 4
  %slt = icmp slt i32 %loadtmp16, 2
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %loadtmp17 = load i32, ptr %i, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp17, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

while.exit:                                       ; preds = %while.cond
  %loadtmp18 = load i32, ptr %i, align 4
  %s.sext19 = sext i32 %loadtmp18 to i64
  %7 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext19)
  store i32 0, ptr %k, align 4
  br label %loop.body

add.ov.fail:                                      ; preds = %while.body
  %8 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %while.body
  store i32 %add.val, ptr %i, align 4
  br label %while.cond

loop.body:                                        ; preds = %if.end, %while.exit
  %loadtmp20 = load i32, ptr %k, align 4
  %add.ov.res21 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp20, i32 1)
  %add.val22 = extractvalue { i32, i1 } %add.ov.res21, 0
  %add.ov.flag23 = extractvalue { i32, i1 } %add.ov.res21, 1
  br i1 %add.ov.flag23, label %add.ov.fail24, label %add.ov.ok25

loop.exit:                                        ; preds = %if.then
  %loadtmp27 = load i32, ptr %k, align 4
  %s.sext28 = sext i32 %loadtmp27 to i64
  %9 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext28)
  store i32 0, ptr %j, align 4
  br label %for.cond

add.ov.fail24:                                    ; preds = %loop.body
  %10 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok25:                                      ; preds = %loop.body
  store i32 %add.val22, ptr %k, align 4
  %loadtmp26 = load i32, ptr %k, align 4
  %eq = icmp eq i32 %loadtmp26, 3
  br i1 %eq, label %if.then, label %if.end

if.then:                                          ; preds = %add.ov.ok25
  br label %loop.exit

if.end:                                           ; preds = %break.dead, %add.ov.ok25
  br label %loop.body

break.dead:                                       ; No predecessors!
  br label %if.end

for.cond:                                         ; preds = %add.ov.ok38, %loop.exit
  %loadtmp29 = load i32, ptr %j, align 4
  %slt30 = icmp slt i32 %loadtmp29, 2
  br i1 %slt30, label %for.body, label %for.exit

for.body:                                         ; preds = %for.cond
  %loadtmp31 = load i32, ptr %j, align 4
  %s.sext32 = sext i32 %loadtmp31 to i64
  %11 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext32)
  br label %for.step

for.step:                                         ; preds = %for.body
  %loadtmp33 = load i32, ptr %j, align 4
  %add.ov.res34 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp33, i32 1)
  %add.val35 = extractvalue { i32, i1 } %add.ov.res34, 0
  %add.ov.flag36 = extractvalue { i32, i1 } %add.ov.res34, 1
  br i1 %add.ov.flag36, label %add.ov.fail37, label %add.ov.ok38

for.exit:                                         ; preds = %for.cond
  %arr.lit.elem = getelementptr [3 x i32], ptr %arr.lit.tmp, i64 0, i64 0
  store i32 10, ptr %arr.lit.elem, align 4
  %arr.lit.elem39 = getelementptr [3 x i32], ptr %arr.lit.tmp, i64 0, i64 1
  store i32 20, ptr %arr.lit.elem39, align 4
  %arr.lit.elem40 = getelementptr [3 x i32], ptr %arr.lit.tmp, i64 0, i64 2
  store i32 30, ptr %arr.lit.elem40, align 4
  %agg.copy.load = load [3 x i32], ptr %arr.lit.tmp, align 4
  store [3 x i32] %agg.copy.load, ptr %arr, align 4
  %arr.decay = getelementptr [3 x i32], ptr %arr, i64 0, i64 0
  br i1 true, label %bounds.ok, label %bounds.fail

add.ov.fail37:                                    ; preds = %for.step
  %12 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok38:                                      ; preds = %for.step
  store i32 %add.val35, ptr %j, align 4
  br label %for.cond

bounds.fail:                                      ; preds = %for.exit
  %13 = call i64 @write(i32 2, ptr @gstr.4, i64 47)
  call void @abort() #3
  unreachable

bounds.ok:                                        ; preds = %for.exit
  %arr.elem.ptr = getelementptr i32, ptr %arr.decay, i64 2
  %loadtmp41 = load i32, ptr %arr.elem.ptr, align 4
  %u.zext = zext i32 %loadtmp41 to i64
  %14 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext)
  store i32 5, ptr %x, align 4
  store ptr %x, ptr %px, align 8
  %loadtmp42 = load ptr, ptr %px, align 8
  %ptr.isnull = icmp eq ptr %loadtmp42, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %bounds.ok
  %15 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %bounds.ok
  %loadtmp43 = load i32, ptr %loadtmp42, align 4
  %s.sext44 = sext i32 %loadtmp43 to i64
  %16 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext44)
  store { ptr, i64, i64 } zeroinitializer, ptr %list, align 8
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 2
  %list.len = load i64, ptr %list.len.ptr, align 8
  %list.cap = load i64, ptr %list.cap.ptr, align 8
  %list.grow = icmp uge i64 %list.len, %list.cap
  br i1 %list.grow, label %list.grow.bb, label %list.after.grow

list.grow.bb:                                     ; preds = %ptr.null.ok
  %17 = icmp eq i64 %list.cap, 0
  %18 = mul i64 %list.cap, 2
  %list.newcap = select i1 %17, i64 4, i64 %18
  %list.bytes = mul i64 %list.newcap, 4
  %list.olddata = load ptr, ptr %list.data.ptr, align 8
  %list.newdata = call ptr @realloc(ptr %list.olddata, i64 %list.bytes)
  store ptr %list.newdata, ptr %list.data.ptr, align 8
  store i64 %list.newcap, ptr %list.cap.ptr, align 8
  br label %list.after.grow

list.after.grow:                                  ; preds = %list.grow.bb, %ptr.null.ok
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.push.ptr = getelementptr i32, ptr %list.data, i64 %list.len
  store i32 100, ptr %list.push.ptr, align 4
  %19 = add i64 %list.len, 1
  store i64 %19, ptr %list.len.ptr, align 8
  %list.data.ptr45 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 0
  %list.len.ptr46 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 1
  %list.cap.ptr47 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 2
  %list.len48 = load i64, ptr %list.len.ptr46, align 8
  %list.cap49 = load i64, ptr %list.cap.ptr47, align 8
  %list.grow50 = icmp uge i64 %list.len48, %list.cap49
  br i1 %list.grow50, label %list.grow.bb51, label %list.after.grow52

list.grow.bb51:                                   ; preds = %list.after.grow
  %20 = icmp eq i64 %list.cap49, 0
  %21 = mul i64 %list.cap49, 2
  %list.newcap53 = select i1 %20, i64 4, i64 %21
  %list.bytes54 = mul i64 %list.newcap53, 4
  %list.olddata55 = load ptr, ptr %list.data.ptr45, align 8
  %list.newdata56 = call ptr @realloc(ptr %list.olddata55, i64 %list.bytes54)
  store ptr %list.newdata56, ptr %list.data.ptr45, align 8
  store i64 %list.newcap53, ptr %list.cap.ptr47, align 8
  br label %list.after.grow52

list.after.grow52:                                ; preds = %list.grow.bb51, %list.after.grow
  %list.data57 = load ptr, ptr %list.data.ptr45, align 8
  %list.push.ptr58 = getelementptr i32, ptr %list.data57, i64 %list.len48
  store i32 200, ptr %list.push.ptr58, align 4
  %22 = add i64 %list.len48, 1
  store i64 %22, ptr %list.len.ptr46, align 8
  %list.data.ptr59 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 0
  %list.len.ptr60 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 1
  %list.cap.ptr61 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 2
  %list.len62 = load i64, ptr %list.len.ptr60, align 8
  %23 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %list.len62)
  %list.data.ptr63 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 0
  %list.len.ptr64 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 1
  %list.cap.ptr65 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 2
  %list.len66 = load i64, ptr %list.len.ptr64, align 8
  %list.newlen = sub i64 %list.len66, 1
  store i64 %list.newlen, ptr %list.len.ptr64, align 8
  %list.data67 = load ptr, ptr %list.data.ptr63, align 8
  %list.pop.ptr = getelementptr i32, ptr %list.data67, i64 %list.newlen
  %list.pop.val = load i32, ptr %list.pop.ptr, align 4
  %u.zext68 = zext i32 %list.pop.val to i64
  %24 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext68)
  %loadtmp69 = load { ptr, i64, i64 }, ptr %list, align 8
  store { ptr, i64, i64 } %loadtmp69, ptr %list.tmp, align 8
  %list.data.ptr70 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp, i32 0, i32 0
  %list.data71 = load ptr, ptr %list.data.ptr70, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data71, i64 0
  %loadtmp72 = load i32, ptr %list.elem.ptr, align 4
  %u.zext73 = zext i32 %loadtmp72 to i64
  %25 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext73)
  %list.data.ptr74 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 0
  %list.len.ptr75 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 1
  %list.cap.ptr76 = getelementptr inbounds { ptr, i64, i64 }, ptr %list, i32 0, i32 2
  %list.data77 = load ptr, ptr %list.data.ptr74, align 8
  call void @free(ptr %list.data77)
  store ptr null, ptr %list.data.ptr74, align 8
  store i64 0, ptr %list.len.ptr75, align 8
  store i64 0, ptr %list.cap.ptr76, align 8
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare i64 @write(i32, ptr, i64)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.sadd.with.overflow.i32(i32, i32) #2

declare i32 @printf(ptr, ...)

; Function Attrs: sspstrong
define i64 @"identity__G_3:64:0:S:0:I::i64"(i64 %x) #0 {
entry:
  %x.addr = alloca i64, align 8
  store i64 %x, ptr %x.addr, align 8
  %loadtmp = load i64, ptr %x.addr, align 8
  ret i64 %loadtmp

ret.dead:                                         ; No predecessors!
  unreachable
}

declare ptr @realloc(ptr, i64)

declare void @free(ptr)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
