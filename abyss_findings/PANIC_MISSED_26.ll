; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Pair = type { { ptr, i64, i64 }, i64 }

@gstr = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@gstr.1 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.2 = private unnamed_addr constant [16 x i8] c"hello world 123\00"
@gstr.3 = private unnamed_addr constant [49 x i8] c"stobx runtime panic: string slice out of bounds\0A\00"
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
  %t = alloca ptr, align 8
  store ptr @gstr.2, ptr %t, align 8
  %loadtmp = load ptr, ptr %t, align 8
  %slice.isnull = icmp eq ptr %loadtmp, null
  br i1 %slice.isnull, label %slice.null, label %slice.nonnull

slice.null:                                       ; preds = %entry
  br label %slice.merge

slice.nonnull:                                    ; preds = %entry
  %slice.strlen = call i64 @strlen(ptr %loadtmp)
  br label %slice.merge

slice.merge:                                      ; preds = %slice.nonnull, %slice.null
  %slice.totallen = phi i64 [ 0, %slice.null ], [ %slice.strlen, %slice.nonnull ]
  %slice.egtl = icmp ugt i64 4, %slice.totallen
  %slice.bad = or i1 true, %slice.egtl
  br i1 %slice.bad, label %slice.fail, label %slice.ok

slice.fail:                                       ; preds = %slice.merge
  %0 = call i64 @write(i32 2, ptr @gstr.3, i64 48)
  call void @abort() #3
  unreachable

slice.ok:                                         ; preds = %slice.merge
  %1 = icmp ugt i64 4, %slice.totallen
  %slice.end = select i1 %1, i64 %slice.totallen, i64 4
  %2 = icmp ugt i64 8, %slice.end
  %slice.start = select i1 %2, i64 %slice.end, i64 8
  %slice.len = sub i64 %slice.end, %slice.start
  %slice.alloc = add i64 %slice.len, 1
  %slice.buf = call ptr @malloc(i64 %slice.alloc)
  %slice.hasbytes = icmp ugt i64 %slice.len, 0
  br i1 %slice.hasbytes, label %slice.copy, label %slice.done

slice.copy:                                       ; preds = %slice.ok
  %slice.src = getelementptr i8, ptr %loadtmp, i64 %slice.start
  %3 = call ptr @memcpy(ptr %slice.buf, ptr %slice.src, i64 %slice.len)
  br label %slice.done

slice.done:                                       ; preds = %slice.copy, %slice.ok
  %slice.term = getelementptr i8, ptr %slice.buf, i64 %slice.len
  store i8 0, ptr %slice.term, align 1
  %len.isnull = icmp eq ptr %slice.buf, null
  br i1 %len.isnull, label %len.null, label %len.nonnull

len.null:                                         ; preds = %slice.done
  br label %len.merge

len.nonnull:                                      ; preds = %slice.done
  %len.call = call i64 @strlen(ptr %slice.buf)
  br label %len.merge

len.merge:                                        ; preds = %len.nonnull, %len.null
  %len.res = phi i64 [ 0, %len.null ], [ %len.call, %len.nonnull ]
  %4 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %len.res)
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare void @free(ptr)

declare i64 @write(i32, ptr, i64)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.sadd.with.overflow.i64(i64, i64) #2

declare i64 @strlen(ptr)

declare ptr @malloc(i64)

declare ptr @memcpy(ptr, ptr, i64)

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
