; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Stats = type { i64 }

@gstr = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@gstr.1 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"

; Function Attrs: sspstrong
define void @bumpSpaces(ptr %st) #0 {
entry:
  %st.addr = alloca ptr, align 8
  store ptr %st, ptr %st.addr, align 8
  %ptr.obj.load = load ptr, ptr %st.addr, align 8
  %ptr.isnull = icmp eq ptr %ptr.obj.load, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %entry
  %field.ptr = getelementptr inbounds %Stats, ptr %ptr.obj.load, i32 0, i32 0
  %ptr.obj.load1 = load ptr, ptr %st.addr, align 8
  %ptr.isnull2 = icmp eq ptr %ptr.obj.load1, null
  br i1 %ptr.isnull2, label %ptr.null.fail3, label %ptr.null.ok4

ptr.null.fail3:                                   ; preds = %ptr.null.ok
  %1 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok4:                                     ; preds = %ptr.null.ok
  %field.ptr5 = getelementptr inbounds %Stats, ptr %ptr.obj.load1, i32 0, i32 0
  %loadtmp = load i64, ptr %field.ptr5, align 8
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp, i64 1)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %ptr.null.ok4
  %2 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %ptr.null.ok4
  store i64 %add.val, ptr %field.ptr, align 8
  ret void
}

; Function Attrs: sspstrong
define i64 @cleanFn(i64 %x) #0 {
entry:
  %x.addr = alloca i64, align 8
  store i64 %x, ptr %x.addr, align 8
  %loadtmp = load i64, ptr %x.addr, align 8
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp, i64 1)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %entry
  ret i64 %add.val

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %Stats.lit = alloca %Stats, align 8
  %st = alloca %Stats, align 8
  store %Stats zeroinitializer, ptr %Stats.lit, align 8
  %spaces.lit.ptr = getelementptr inbounds %Stats, ptr %Stats.lit, i32 0, i32 0
  store i64 0, ptr %spaces.lit.ptr, align 8
  %Stats.lit.val = load %Stats, ptr %Stats.lit, align 8
  store %Stats %Stats.lit.val, ptr %st, align 8
  call void @bumpSpaces(ptr %st)
  %field.ptr = getelementptr inbounds %Stats, ptr %st, i32 0, i32 0
  %loadtmp = load i64, ptr %field.ptr, align 8
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %loadtmp)
  %calltmp = call i64 @cleanFn(i64 41)
  %1 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %calltmp)
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare i64 @write(i32, ptr, i64)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.sadd.with.overflow.i64(i64, i64) #2

declare void @free(ptr)

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
