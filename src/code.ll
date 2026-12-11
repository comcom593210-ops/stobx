; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Point = type { i32, i32 }

@gstr = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@fmt.u64 = private constant [6 x i8] c"%llu\0A\00"

; Function Attrs: sspstrong
define i32 @Point__getX(ptr %self) #0 {
entry:
  %self.addr = alloca ptr, align 8
  store ptr %self, ptr %self.addr, align 8
  %ptr.obj.load = load ptr, ptr %self.addr, align 8
  %ptr.isnull = icmp eq ptr %ptr.obj.load, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #2
  unreachable

ptr.null.ok:                                      ; preds = %entry
  %field.ptr = getelementptr inbounds %Point, ptr %ptr.obj.load, i32 0, i32 0
  %loadtmp = load i32, ptr %field.ptr, align 4
  ret i32 %loadtmp

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %Point.lit = alloca %Point, align 8
  %p = alloca %Point, align 8
  store %Point zeroinitializer, ptr %Point.lit, align 4
  %x.lit.ptr = getelementptr inbounds %Point, ptr %Point.lit, i32 0, i32 0
  store i32 7, ptr %x.lit.ptr, align 4
  %y.lit.ptr = getelementptr inbounds %Point, ptr %Point.lit, i32 0, i32 1
  store i32 9, ptr %y.lit.ptr, align 4
  %Point.lit.val = load %Point, ptr %Point.lit, align 4
  store %Point %Point.lit.val, ptr %p, align 4
  %calltmp = call i32 @Point__getX(ptr %p)
  %u.zext = zext i32 %calltmp to i64
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext)
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare i64 @write(i32, ptr, i64)

declare void @abort()

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { noreturn }
