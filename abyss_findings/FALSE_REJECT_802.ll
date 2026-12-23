; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Pair = type { { ptr, i64, i64 }, i64 }

@gstr = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@gstr.1 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@fmt.u64 = private constant [6 x i8] c"%llu\0A\00"

; Function Attrs: sspstrong
define i64 @take({ ptr, i64, i64 } %a) #0 {
entry:
  %a.addr = alloca { ptr, i64, i64 }, align 8
  store { ptr, i64, i64 } %a, ptr %a.addr, align 8
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a.addr, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a.addr, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a.addr, i32 0, i32 2
  %list.len = load i64, ptr %list.len.ptr, align 8
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a.addr, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a.addr, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a.addr, i32 0, i32 2
  %retdrop.data = load ptr, ptr %retdrop.data.ptr, align 8
  %retdrop.isnull = icmp eq ptr %retdrop.data, null
  br i1 %retdrop.isnull, label %retdrop.done, label %retdrop.free

retdrop.free:                                     ; preds = %entry
  call void @free(ptr %retdrop.data)
  store ptr null, ptr %retdrop.data.ptr, align 8
  store i64 0, ptr %retdrop.len.ptr, align 8
  store i64 0, ptr %retdrop.cap.ptr, align 8
  br label %retdrop.done

retdrop.done:                                     ; preds = %retdrop.free, %entry
  ret i64 %list.len

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i64 @bump(ptr %a) #0 {
entry:
  %a.addr = alloca ptr, align 8
  store ptr %a, ptr %a.addr, align 8
  %loadtmp = load ptr, ptr %a.addr, align 8
  %ptr.isnull = icmp eq ptr %loadtmp, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %entry
  %loadtmp1 = load ptr, ptr %a.addr, align 8
  %ptr.isnull2 = icmp eq ptr %loadtmp1, null
  br i1 %ptr.isnull2, label %ptr.null.fail3, label %ptr.null.ok4

ptr.null.fail3:                                   ; preds = %ptr.null.ok
  %1 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok4:                                     ; preds = %ptr.null.ok
  %loadtmp5 = load i64, ptr %loadtmp1, align 8
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp5, i64 1)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %ptr.null.ok4
  %2 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %ptr.null.ok4
  store i64 %add.val, ptr %loadtmp, align 8
  %loadtmp6 = load ptr, ptr %a.addr, align 8
  %ptr.isnull7 = icmp eq ptr %loadtmp6, null
  br i1 %ptr.isnull7, label %ptr.null.fail8, label %ptr.null.ok9

ptr.null.fail8:                                   ; preds = %add.ov.ok
  %3 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok9:                                     ; preds = %add.ov.ok
  %loadtmp10 = load i64, ptr %loadtmp6, align 8
  ret i64 %loadtmp10

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i64 @addTo(ptr %a, ptr %b) #0 {
entry:
  %b.addr = alloca ptr, align 8
  %a.addr = alloca ptr, align 8
  store ptr %a, ptr %a.addr, align 8
  store ptr %b, ptr %b.addr, align 8
  %loadtmp = load ptr, ptr %a.addr, align 8
  %ptr.isnull = icmp eq ptr %loadtmp, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %entry
  %0 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %entry
  %loadtmp1 = load ptr, ptr %a.addr, align 8
  %ptr.isnull2 = icmp eq ptr %loadtmp1, null
  br i1 %ptr.isnull2, label %ptr.null.fail3, label %ptr.null.ok4

ptr.null.fail3:                                   ; preds = %ptr.null.ok
  %1 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok4:                                     ; preds = %ptr.null.ok
  %loadtmp5 = load i64, ptr %loadtmp1, align 8
  %loadtmp6 = load ptr, ptr %b.addr, align 8
  %ptr.isnull7 = icmp eq ptr %loadtmp6, null
  br i1 %ptr.isnull7, label %ptr.null.fail8, label %ptr.null.ok9

ptr.null.fail8:                                   ; preds = %ptr.null.ok4
  %2 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok9:                                     ; preds = %ptr.null.ok4
  %loadtmp10 = load i64, ptr %loadtmp6, align 8
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp5, i64 %loadtmp10)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %ptr.null.ok9
  %3 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %ptr.null.ok9
  store i64 %add.val, ptr %loadtmp, align 8
  %loadtmp11 = load ptr, ptr %a.addr, align 8
  %ptr.isnull12 = icmp eq ptr %loadtmp11, null
  br i1 %ptr.isnull12, label %ptr.null.fail13, label %ptr.null.ok14

ptr.null.fail13:                                  ; preds = %add.ov.ok
  %4 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok14:                                    ; preds = %add.ov.ok
  %loadtmp15 = load i64, ptr %loadtmp11, align 8
  ret i64 %loadtmp15

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i64 @consumePair(%Pair %p) #0 {
entry:
  %p.addr = alloca %Pair, align 8
  store %Pair %p, ptr %p.addr, align 8
  %field.ptr = getelementptr inbounds %Pair, ptr %p.addr, i32 0, i32 1
  %loadtmp = load i64, ptr %field.ptr, align 8
  %autodrop.field = getelementptr inbounds %Pair, ptr %p.addr, i32 0, i32 0
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field, i32 0, i32 2
  %retdrop.data = load ptr, ptr %retdrop.data.ptr, align 8
  %retdrop.isnull = icmp eq ptr %retdrop.data, null
  br i1 %retdrop.isnull, label %retdrop.done, label %retdrop.free

retdrop.free:                                     ; preds = %entry
  call void @free(ptr %retdrop.data)
  store ptr null, ptr %retdrop.data.ptr, align 8
  store i64 0, ptr %retdrop.len.ptr, align 8
  store i64 0, ptr %retdrop.cap.ptr, align 8
  br label %retdrop.done

retdrop.done:                                     ; preds = %retdrop.free, %entry
  ret i64 %loadtmp

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define ptr @pickBoth(ptr %a, ptr %b) #0 {
entry:
  %b.addr = alloca ptr, align 8
  %a.addr = alloca ptr, align 8
  store ptr %a, ptr %a.addr, align 8
  store ptr %b, ptr %b.addr, align 8
  %loadtmp = load ptr, ptr %a.addr, align 8
  ret ptr %loadtmp

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %w1 = alloca i64, align 8
  %v = alloca { ptr, i64, i64 }, align 8
  %flag = alloca i1, align 1
  store i1 true, ptr %flag, align 1
  store { ptr, i64, i64 } zeroinitializer, ptr %v, align 8
  store i64 0, ptr %w1, align 8
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok, %entry
  %loadtmp = load i64, ptr %w1, align 8
  %slt = icmp slt i64 %loadtmp, 1
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %loadtmp1 = load i1, ptr %flag, align 1
  br i1 %loadtmp1, label %if.then, label %if.end

while.exit:                                       ; preds = %while.cond
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 2
  %retdrop.data = load ptr, ptr %retdrop.data.ptr, align 8
  %retdrop.isnull = icmp eq ptr %retdrop.data, null
  br i1 %retdrop.isnull, label %retdrop.done, label %retdrop.free

if.then:                                          ; preds = %while.body
  %loadtmp2 = load { ptr, i64, i64 }, ptr %v, align 8
  %move.zero.data = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 0
  %move.zero.len = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 1
  %move.zero.cap = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 2
  store ptr null, ptr %move.zero.data, align 8
  store i64 0, ptr %move.zero.len, align 8
  store i64 0, ptr %move.zero.cap, align 8
  %calltmp = call i64 @take({ ptr, i64, i64 } %loadtmp2)
  %0 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %calltmp)
  %assigndrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 0
  %assigndrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 1
  %assigndrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %v, i32 0, i32 2
  %assigndrop.data = load ptr, ptr %assigndrop.data.ptr, align 8
  %assigndrop.isnull = icmp eq ptr %assigndrop.data, null
  br i1 %assigndrop.isnull, label %assigndrop.done, label %assigndrop.free

if.end:                                           ; preds = %assigndrop.done, %while.body
  %loadtmp3 = load i64, ptr %w1, align 8
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp3, i64 1)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

assigndrop.free:                                  ; preds = %if.then
  call void @free(ptr %assigndrop.data)
  store ptr null, ptr %assigndrop.data.ptr, align 8
  store i64 0, ptr %assigndrop.len.ptr, align 8
  store i64 0, ptr %assigndrop.cap.ptr, align 8
  br label %assigndrop.done

assigndrop.done:                                  ; preds = %assigndrop.free, %if.then
  store { ptr, i64, i64 } zeroinitializer, ptr %v, align 8
  br label %if.end

add.ov.fail:                                      ; preds = %if.end
  %1 = call i64 @write(i32 2, ptr @gstr.1, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %if.end
  store i64 %add.val, ptr %w1, align 8
  br label %while.cond

retdrop.free:                                     ; preds = %while.exit
  call void @free(ptr %retdrop.data)
  store ptr null, ptr %retdrop.data.ptr, align 8
  store i64 0, ptr %retdrop.len.ptr, align 8
  store i64 0, ptr %retdrop.cap.ptr, align 8
  br label %retdrop.done

retdrop.done:                                     ; preds = %retdrop.free, %while.exit
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare void @free(ptr)

declare i64 @write(i32, ptr, i64)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.sadd.with.overflow.i64(i64, i64) #2

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
