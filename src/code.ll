; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Stats = type { i64, i64 }

@gstr = private unnamed_addr constant [63 x i8] c"stobx runtime panic: string index out of bounds (null string)\0A\00"
@gstr.1 = private unnamed_addr constant [49 x i8] c"stobx runtime panic: string index out of bounds\0A\00"
@gstr.2 = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@gstr.3 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.4 = private unnamed_addr constant [17 x i8] c"stobx 2026 rocks\00"
@gstr.5 = private unnamed_addr constant [1 x i8] zeroinitializer
@fmt.str = private constant [4 x i8] c"%s\0A\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"
@fmt.u64 = private constant [6 x i8] c"%llu\0A\00"
@gstr.6 = private unnamed_addr constant [3 x i8] c"hi\00"

; Function Attrs: sspstrong
define ptr @scanText(ptr %src, ptr %stats, ptr %out) #0 {
entry:
  %ch = alloca i8, align 1
  %inWord = alloca i1, align 1
  %start = alloca i64, align 8
  %i = alloca i64, align 8
  %out.addr = alloca ptr, align 8
  %stats.addr = alloca ptr, align 8
  %src.addr = alloca ptr, align 8
  store ptr %src, ptr %src.addr, align 8
  store ptr %stats, ptr %stats.addr, align 8
  store ptr %out, ptr %out.addr, align 8
  store i64 0, ptr %i, align 8
  store i64 0, ptr %start, align 8
  store i1 false, ptr %inWord, align 1
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok49, %entry
  %loadtmp = load i64, ptr %i, align 8
  %loadtmp1 = load ptr, ptr %src.addr, align 8
  %len.isnull = icmp eq ptr %loadtmp1, null
  br i1 %len.isnull, label %len.null, label %len.nonnull

while.body:                                       ; preds = %len.merge
  %loadtmp2 = load ptr, ptr %src.addr, align 8
  %loadtmp3 = load i64, ptr %i, align 8
  %str.idx.isnull = icmp eq ptr %loadtmp2, null
  br i1 %str.idx.isnull, label %str.idx.nullfail, label %str.idx.checklen

while.exit:                                       ; preds = %len.merge
  %loadtmp50 = load i1, ptr %inWord, align 1
  br i1 %loadtmp50, label %if.then51, label %if.end52

len.null:                                         ; preds = %while.cond
  br label %len.merge

len.nonnull:                                      ; preds = %while.cond
  %len.call = call i64 @strlen(ptr %loadtmp1)
  br label %len.merge

len.merge:                                        ; preds = %len.nonnull, %len.null
  %len.res = phi i64 [ 0, %len.null ], [ %len.call, %len.nonnull ]
  %ult = icmp ult i64 %loadtmp, %len.res
  br i1 %ult, label %while.body, label %while.exit

str.idx.nullfail:                                 ; preds = %while.body
  %0 = call i64 @write(i32 2, ptr @gstr, i64 62)
  call void @abort() #3
  unreachable

str.idx.checklen:                                 ; preds = %while.body
  %str.isnull = icmp eq ptr %loadtmp2, null
  br i1 %str.isnull, label %str.len.null, label %str.len.nonnull

str.len.null:                                     ; preds = %str.idx.checklen
  br label %str.len.merge

str.len.nonnull:                                  ; preds = %str.idx.checklen
  %str.len.call = call i64 @strlen(ptr %loadtmp2)
  br label %str.len.merge

str.len.merge:                                    ; preds = %str.len.nonnull, %str.len.null
  %str.safelen = phi i64 [ 0, %str.len.null ], [ %str.len.call, %str.len.nonnull ]
  %str.idx.ge0 = icmp sge i64 %loadtmp3, 0
  %str.idx.ltlen = icmp ult i64 %loadtmp3, %str.safelen
  %str.idx.inbounds = and i1 %str.idx.ge0, %str.idx.ltlen
  br i1 %str.idx.inbounds, label %str.idx.ok, label %str.idx.fail

str.idx.fail:                                     ; preds = %str.len.merge
  %1 = call i64 @write(i32 2, ptr @gstr.1, i64 48)
  call void @abort() #3
  unreachable

str.idx.ok:                                       ; preds = %str.len.merge
  %str.idx.ptr = getelementptr i8, ptr %loadtmp2, i64 %loadtmp3
  %str.idx.val = load i8, ptr %str.idx.ptr, align 1
  store i8 %str.idx.val, ptr %ch, align 1
  %loadtmp4 = load i8, ptr %ch, align 1
  %eq = icmp eq i8 %loadtmp4, 32
  br i1 %eq, label %if.then, label %if.else

if.then:                                          ; preds = %str.idx.ok
  %ptr.obj.load = load ptr, ptr %stats.addr, align 8
  %ptr.isnull = icmp eq ptr %ptr.obj.load, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

if.else:                                          ; preds = %str.idx.ok
  %loadtmp20 = load i8, ptr %ch, align 1
  %uge = icmp uge i8 %loadtmp20, 48
  br i1 %uge, label %land.rhs, label %land.end

if.end:                                           ; preds = %if.end42, %if.end13
  %loadtmp44 = load i64, ptr %i, align 8
  %add.ov.res45 = call { i64, i1 } @llvm.uadd.with.overflow.i64(i64 %loadtmp44, i64 1)
  %add.val46 = extractvalue { i64, i1 } %add.ov.res45, 0
  %add.ov.flag47 = extractvalue { i64, i1 } %add.ov.res45, 1
  br i1 %add.ov.flag47, label %add.ov.fail48, label %add.ov.ok49

ptr.null.fail:                                    ; preds = %if.then
  %2 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %if.then
  %field.ptr = getelementptr inbounds %Stats, ptr %ptr.obj.load, i32 0, i32 0
  %ptr.obj.load5 = load ptr, ptr %stats.addr, align 8
  %ptr.isnull6 = icmp eq ptr %ptr.obj.load5, null
  br i1 %ptr.isnull6, label %ptr.null.fail7, label %ptr.null.ok8

ptr.null.fail7:                                   ; preds = %ptr.null.ok
  %3 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok8:                                     ; preds = %ptr.null.ok
  %field.ptr9 = getelementptr inbounds %Stats, ptr %ptr.obj.load5, i32 0, i32 0
  %loadtmp10 = load i64, ptr %field.ptr9, align 8
  %add.ov.res = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp10, i64 1)
  %add.val = extractvalue { i64, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i64, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %ptr.null.ok8
  %4 = call i64 @write(i32 2, ptr @gstr.3, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %ptr.null.ok8
  store i64 %add.val, ptr %field.ptr, align 8
  %loadtmp11 = load i1, ptr %inWord, align 1
  br i1 %loadtmp11, label %if.then12, label %if.end13

if.then12:                                        ; preds = %add.ov.ok
  %self.ptr.load = load ptr, ptr %out.addr, align 8
  %ptr.isnull14 = icmp eq ptr %self.ptr.load, null
  br i1 %ptr.isnull14, label %ptr.null.fail15, label %ptr.null.ok16

if.end13:                                         ; preds = %list.after.grow, %add.ov.ok
  br label %if.end

ptr.null.fail15:                                  ; preds = %if.then12
  %5 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok16:                                    ; preds = %if.then12
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load, i32 0, i32 2
  %loadtmp17 = load ptr, ptr %src.addr, align 8
  %loadtmp18 = load i64, ptr %start, align 8
  %loadtmp19 = load i64, ptr %i, align 8
  %slice.isnull = icmp eq ptr %loadtmp17, null
  br i1 %slice.isnull, label %slice.null, label %slice.nonnull

slice.null:                                       ; preds = %ptr.null.ok16
  br label %slice.merge

slice.nonnull:                                    ; preds = %ptr.null.ok16
  %slice.strlen = call i64 @strlen(ptr %loadtmp17)
  br label %slice.merge

slice.merge:                                      ; preds = %slice.nonnull, %slice.null
  %slice.totallen = phi i64 [ 0, %slice.null ], [ %slice.strlen, %slice.nonnull ]
  %6 = icmp ugt i64 %loadtmp19, %slice.totallen
  %slice.end = select i1 %6, i64 %slice.totallen, i64 %loadtmp19
  %7 = icmp ugt i64 %loadtmp18, %slice.end
  %slice.start = select i1 %7, i64 %slice.end, i64 %loadtmp18
  %slice.len = sub i64 %slice.end, %slice.start
  %slice.alloc = add i64 %slice.len, 1
  %slice.buf = call ptr @malloc(i64 %slice.alloc)
  %slice.hasbytes = icmp ugt i64 %slice.len, 0
  br i1 %slice.hasbytes, label %slice.copy, label %slice.done

slice.copy:                                       ; preds = %slice.merge
  %slice.src = getelementptr i8, ptr %loadtmp17, i64 %slice.start
  %8 = call ptr @memcpy(ptr %slice.buf, ptr %slice.src, i64 %slice.len)
  br label %slice.done

slice.done:                                       ; preds = %slice.copy, %slice.merge
  %slice.term = getelementptr i8, ptr %slice.buf, i64 %slice.len
  store i8 0, ptr %slice.term, align 1
  %list.len = load i64, ptr %list.len.ptr, align 8
  %list.cap = load i64, ptr %list.cap.ptr, align 8
  %list.grow = icmp uge i64 %list.len, %list.cap
  br i1 %list.grow, label %list.grow.bb, label %list.after.grow

list.grow.bb:                                     ; preds = %slice.done
  %9 = icmp eq i64 %list.cap, 0
  %10 = mul i64 %list.cap, 2
  %list.newcap = select i1 %9, i64 4, i64 %10
  %list.bytes = mul i64 %list.newcap, 8
  %list.olddata = load ptr, ptr %list.data.ptr, align 8
  %list.newdata = call ptr @realloc(ptr %list.olddata, i64 %list.bytes)
  store ptr %list.newdata, ptr %list.data.ptr, align 8
  store i64 %list.newcap, ptr %list.cap.ptr, align 8
  br label %list.after.grow

list.after.grow:                                  ; preds = %list.grow.bb, %slice.done
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.push.ptr = getelementptr ptr, ptr %list.data, i64 %list.len
  store ptr %slice.buf, ptr %list.push.ptr, align 8
  %11 = add i64 %list.len, 1
  store i64 %11, ptr %list.len.ptr, align 8
  store i1 false, ptr %inWord, align 1
  br label %if.end13

land.rhs:                                         ; preds = %if.else
  %loadtmp21 = load i8, ptr %ch, align 1
  %ule = icmp ule i8 %loadtmp21, 57
  br label %land.end

land.end:                                         ; preds = %land.rhs, %if.else
  %land.val = phi i1 [ false, %if.else ], [ %ule, %land.rhs ]
  br i1 %land.val, label %if.then22, label %if.end23

if.then22:                                        ; preds = %land.end
  %ptr.obj.load24 = load ptr, ptr %stats.addr, align 8
  %ptr.isnull25 = icmp eq ptr %ptr.obj.load24, null
  br i1 %ptr.isnull25, label %ptr.null.fail26, label %ptr.null.ok27

if.end23:                                         ; preds = %add.ov.ok39, %land.end
  %loadtmp40 = load i1, ptr %inWord, align 1
  %lnot = xor i1 %loadtmp40, true
  br i1 %lnot, label %if.then41, label %if.end42

ptr.null.fail26:                                  ; preds = %if.then22
  %12 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok27:                                    ; preds = %if.then22
  %field.ptr28 = getelementptr inbounds %Stats, ptr %ptr.obj.load24, i32 0, i32 1
  %ptr.obj.load29 = load ptr, ptr %stats.addr, align 8
  %ptr.isnull30 = icmp eq ptr %ptr.obj.load29, null
  br i1 %ptr.isnull30, label %ptr.null.fail31, label %ptr.null.ok32

ptr.null.fail31:                                  ; preds = %ptr.null.ok27
  %13 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok32:                                    ; preds = %ptr.null.ok27
  %field.ptr33 = getelementptr inbounds %Stats, ptr %ptr.obj.load29, i32 0, i32 1
  %loadtmp34 = load i64, ptr %field.ptr33, align 8
  %add.ov.res35 = call { i64, i1 } @llvm.sadd.with.overflow.i64(i64 %loadtmp34, i64 1)
  %add.val36 = extractvalue { i64, i1 } %add.ov.res35, 0
  %add.ov.flag37 = extractvalue { i64, i1 } %add.ov.res35, 1
  br i1 %add.ov.flag37, label %add.ov.fail38, label %add.ov.ok39

add.ov.fail38:                                    ; preds = %ptr.null.ok32
  %14 = call i64 @write(i32 2, ptr @gstr.3, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok39:                                      ; preds = %ptr.null.ok32
  store i64 %add.val36, ptr %field.ptr28, align 8
  br label %if.end23

if.then41:                                        ; preds = %if.end23
  %loadtmp43 = load i64, ptr %i, align 8
  store i64 %loadtmp43, ptr %start, align 8
  store i1 true, ptr %inWord, align 1
  br label %if.end42

if.end42:                                         ; preds = %if.then41, %if.end23
  br label %if.end

add.ov.fail48:                                    ; preds = %if.end
  %15 = call i64 @write(i32 2, ptr @gstr.3, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok49:                                      ; preds = %if.end
  store i64 %add.val46, ptr %i, align 8
  br label %while.cond

if.then51:                                        ; preds = %while.exit
  %self.ptr.load53 = load ptr, ptr %out.addr, align 8
  %ptr.isnull54 = icmp eq ptr %self.ptr.load53, null
  br i1 %ptr.isnull54, label %ptr.null.fail55, label %ptr.null.ok56

if.end52:                                         ; preds = %list.after.grow83, %while.exit
  %loadtmp90 = load ptr, ptr %src.addr, align 8
  ret ptr %loadtmp90

ptr.null.fail55:                                  ; preds = %if.then51
  %16 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok56:                                    ; preds = %if.then51
  %list.data.ptr57 = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load53, i32 0, i32 0
  %list.len.ptr58 = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load53, i32 0, i32 1
  %list.cap.ptr59 = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load53, i32 0, i32 2
  %loadtmp60 = load ptr, ptr %src.addr, align 8
  %loadtmp61 = load i64, ptr %start, align 8
  %loadtmp62 = load i64, ptr %i, align 8
  %slice.isnull63 = icmp eq ptr %loadtmp60, null
  br i1 %slice.isnull63, label %slice.null64, label %slice.nonnull65

slice.null64:                                     ; preds = %ptr.null.ok56
  br label %slice.merge66

slice.nonnull65:                                  ; preds = %ptr.null.ok56
  %slice.strlen67 = call i64 @strlen(ptr %loadtmp60)
  br label %slice.merge66

slice.merge66:                                    ; preds = %slice.nonnull65, %slice.null64
  %slice.totallen68 = phi i64 [ 0, %slice.null64 ], [ %slice.strlen67, %slice.nonnull65 ]
  %17 = icmp ugt i64 %loadtmp62, %slice.totallen68
  %slice.end69 = select i1 %17, i64 %slice.totallen68, i64 %loadtmp62
  %18 = icmp ugt i64 %loadtmp61, %slice.end69
  %slice.start70 = select i1 %18, i64 %slice.end69, i64 %loadtmp61
  %slice.len71 = sub i64 %slice.end69, %slice.start70
  %slice.alloc72 = add i64 %slice.len71, 1
  %slice.buf73 = call ptr @malloc(i64 %slice.alloc72)
  %slice.hasbytes74 = icmp ugt i64 %slice.len71, 0
  br i1 %slice.hasbytes74, label %slice.copy75, label %slice.done76

slice.copy75:                                     ; preds = %slice.merge66
  %slice.src77 = getelementptr i8, ptr %loadtmp60, i64 %slice.start70
  %19 = call ptr @memcpy(ptr %slice.buf73, ptr %slice.src77, i64 %slice.len71)
  br label %slice.done76

slice.done76:                                     ; preds = %slice.copy75, %slice.merge66
  %slice.term78 = getelementptr i8, ptr %slice.buf73, i64 %slice.len71
  store i8 0, ptr %slice.term78, align 1
  %list.len79 = load i64, ptr %list.len.ptr58, align 8
  %list.cap80 = load i64, ptr %list.cap.ptr59, align 8
  %list.grow81 = icmp uge i64 %list.len79, %list.cap80
  br i1 %list.grow81, label %list.grow.bb82, label %list.after.grow83

list.grow.bb82:                                   ; preds = %slice.done76
  %20 = icmp eq i64 %list.cap80, 0
  %21 = mul i64 %list.cap80, 2
  %list.newcap84 = select i1 %20, i64 4, i64 %21
  %list.bytes85 = mul i64 %list.newcap84, 8
  %list.olddata86 = load ptr, ptr %list.data.ptr57, align 8
  %list.newdata87 = call ptr @realloc(ptr %list.olddata86, i64 %list.bytes85)
  store ptr %list.newdata87, ptr %list.data.ptr57, align 8
  store i64 %list.newcap84, ptr %list.cap.ptr59, align 8
  br label %list.after.grow83

list.after.grow83:                                ; preds = %list.grow.bb82, %slice.done76
  %list.data88 = load ptr, ptr %list.data.ptr57, align 8
  %list.push.ptr89 = getelementptr ptr, ptr %list.data88, i64 %list.len79
  store ptr %slice.buf73, ptr %list.push.ptr89, align 8
  %22 = add i64 %list.len79, 1
  store i64 %22, ptr %list.len.ptr58, align 8
  br label %if.end52

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define ptr @longest(ptr %a, ptr %b) #0 {
entry:
  %b.addr = alloca ptr, align 8
  %a.addr = alloca ptr, align 8
  store ptr %a, ptr %a.addr, align 8
  store ptr %b, ptr %b.addr, align 8
  %loadtmp = load ptr, ptr %a.addr, align 8
  %len.isnull = icmp eq ptr %loadtmp, null
  br i1 %len.isnull, label %len.null, label %len.nonnull

len.null:                                         ; preds = %entry
  br label %len.merge

len.nonnull:                                      ; preds = %entry
  %len.call = call i64 @strlen(ptr %loadtmp)
  br label %len.merge

len.merge:                                        ; preds = %len.nonnull, %len.null
  %len.res = phi i64 [ 0, %len.null ], [ %len.call, %len.nonnull ]
  %loadtmp1 = load ptr, ptr %b.addr, align 8
  %len.isnull2 = icmp eq ptr %loadtmp1, null
  br i1 %len.isnull2, label %len.null3, label %len.nonnull4

len.null3:                                        ; preds = %len.merge
  br label %len.merge5

len.nonnull4:                                     ; preds = %len.merge
  %len.call6 = call i64 @strlen(ptr %loadtmp1)
  br label %len.merge5

len.merge5:                                       ; preds = %len.nonnull4, %len.null3
  %len.res7 = phi i64 [ 0, %len.null3 ], [ %len.call6, %len.nonnull4 ]
  %ugt = icmp ugt i64 %len.res, %len.res7
  br i1 %ugt, label %if.then, label %if.end

if.then:                                          ; preds = %len.merge5
  %loadtmp8 = load ptr, ptr %a.addr, align 8
  ret ptr %loadtmp8

if.end:                                           ; preds = %ret.dead, %len.merge5
  %loadtmp9 = load ptr, ptr %b.addr, align 8
  ret ptr %loadtmp9

ret.dead:                                         ; No predecessors!
  br label %if.end

ret.dead10:                                       ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i64 @consume({ ptr, i64, i64 } %nums) #0 {
entry:
  %nums.addr = alloca { ptr, i64, i64 }, align 8
  store { ptr, i64, i64 } %nums, ptr %nums.addr, align 8
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums.addr, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums.addr, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums.addr, i32 0, i32 2
  %list.len = load i64, ptr %list.len.ptr, align 8
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums.addr, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums.addr, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums.addr, i32 0, i32 2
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
define ptr @pickFirst(ptr %a, ptr %b) #0 {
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
  %p = alloca ptr, align 8
  %y = alloca i64, align 8
  %x = alloca i64, align 8
  %nums = alloca { ptr, i64, i64 }, align 8
  %words = alloca { ptr, i64, i64 }, align 8
  %Stats.lit = alloca %Stats, align 8
  %stats = alloca %Stats, align 8
  %text = alloca ptr, align 8
  store ptr @gstr.4, ptr %text, align 8
  store %Stats zeroinitializer, ptr %Stats.lit, align 8
  %spaces.lit.ptr = getelementptr inbounds %Stats, ptr %Stats.lit, i32 0, i32 0
  store i64 0, ptr %spaces.lit.ptr, align 8
  %digits.lit.ptr = getelementptr inbounds %Stats, ptr %Stats.lit, i32 0, i32 1
  store i64 0, ptr %digits.lit.ptr, align 8
  %Stats.lit.val = load %Stats, ptr %Stats.lit, align 8
  store %Stats %Stats.lit.val, ptr %stats, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %words, align 8
  %loadtmp = load ptr, ptr %text, align 8
  %calltmp = call ptr @scanText(ptr %loadtmp, ptr %stats, ptr %words)
  %0 = icmp eq ptr %calltmp, null
  %print.str.safe = select i1 %0, ptr @gstr.5, ptr %calltmp
  %1 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr %print.str.safe)
  %field.ptr = getelementptr inbounds %Stats, ptr %stats, i32 0, i32 0
  %loadtmp1 = load i64, ptr %field.ptr, align 8
  %2 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %loadtmp1)
  %field.ptr2 = getelementptr inbounds %Stats, ptr %stats, i32 0, i32 1
  %loadtmp3 = load i64, ptr %field.ptr2, align 8
  %3 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %loadtmp3)
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %words, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %words, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %words, i32 0, i32 2
  %list.len = load i64, ptr %list.len.ptr, align 8
  %4 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %list.len)
  %loadtmp4 = load ptr, ptr %text, align 8
  %calltmp5 = call ptr @longest(ptr %loadtmp4, ptr @gstr.6)
  %5 = icmp eq ptr %calltmp5, null
  %print.str.safe6 = select i1 %5, ptr @gstr.5, ptr %calltmp5
  %6 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr %print.str.safe6)
  store { ptr, i64, i64 } zeroinitializer, ptr %nums, align 8
  %list.data.ptr7 = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 0
  %list.len.ptr8 = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 1
  %list.cap.ptr9 = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 2
  %list.len10 = load i64, ptr %list.len.ptr8, align 8
  %list.cap = load i64, ptr %list.cap.ptr9, align 8
  %list.grow = icmp uge i64 %list.len10, %list.cap
  br i1 %list.grow, label %list.grow.bb, label %list.after.grow

list.grow.bb:                                     ; preds = %entry
  %7 = icmp eq i64 %list.cap, 0
  %8 = mul i64 %list.cap, 2
  %list.newcap = select i1 %7, i64 4, i64 %8
  %list.bytes = mul i64 %list.newcap, 8
  %list.olddata = load ptr, ptr %list.data.ptr7, align 8
  %list.newdata = call ptr @realloc(ptr %list.olddata, i64 %list.bytes)
  store ptr %list.newdata, ptr %list.data.ptr7, align 8
  store i64 %list.newcap, ptr %list.cap.ptr9, align 8
  br label %list.after.grow

list.after.grow:                                  ; preds = %list.grow.bb, %entry
  %list.data = load ptr, ptr %list.data.ptr7, align 8
  %list.push.ptr = getelementptr i64, ptr %list.data, i64 %list.len10
  store i64 10, ptr %list.push.ptr, align 8
  %9 = add i64 %list.len10, 1
  store i64 %9, ptr %list.len.ptr8, align 8
  %list.data.ptr11 = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 0
  %list.len.ptr12 = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 1
  %list.cap.ptr13 = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 2
  %list.len14 = load i64, ptr %list.len.ptr12, align 8
  %list.cap15 = load i64, ptr %list.cap.ptr13, align 8
  %list.grow16 = icmp uge i64 %list.len14, %list.cap15
  br i1 %list.grow16, label %list.grow.bb17, label %list.after.grow18

list.grow.bb17:                                   ; preds = %list.after.grow
  %10 = icmp eq i64 %list.cap15, 0
  %11 = mul i64 %list.cap15, 2
  %list.newcap19 = select i1 %10, i64 4, i64 %11
  %list.bytes20 = mul i64 %list.newcap19, 8
  %list.olddata21 = load ptr, ptr %list.data.ptr11, align 8
  %list.newdata22 = call ptr @realloc(ptr %list.olddata21, i64 %list.bytes20)
  store ptr %list.newdata22, ptr %list.data.ptr11, align 8
  store i64 %list.newcap19, ptr %list.cap.ptr13, align 8
  br label %list.after.grow18

list.after.grow18:                                ; preds = %list.grow.bb17, %list.after.grow
  %list.data23 = load ptr, ptr %list.data.ptr11, align 8
  %list.push.ptr24 = getelementptr i64, ptr %list.data23, i64 %list.len14
  store i64 20, ptr %list.push.ptr24, align 8
  %12 = add i64 %list.len14, 1
  store i64 %12, ptr %list.len.ptr12, align 8
  %loadtmp25 = load { ptr, i64, i64 }, ptr %nums, align 8
  %move.zero.data = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 0
  %move.zero.len = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 1
  %move.zero.cap = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 2
  store ptr null, ptr %move.zero.data, align 8
  store i64 0, ptr %move.zero.len, align 8
  store i64 0, ptr %move.zero.cap, align 8
  %calltmp26 = call i64 @consume({ ptr, i64, i64 } %loadtmp25)
  %13 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %calltmp26)
  store i64 99, ptr %x, align 8
  store i64 1, ptr %y, align 8
  %calltmp27 = call ptr @pickFirst(ptr %x, ptr %y)
  store ptr %calltmp27, ptr %p, align 8
  %loadtmp28 = load ptr, ptr %p, align 8
  %ptr.isnull = icmp eq ptr %loadtmp28, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %list.after.grow18
  %14 = call i64 @write(i32 2, ptr @gstr.2, i64 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %list.after.grow18
  %loadtmp29 = load i64, ptr %loadtmp28, align 8
  %15 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %loadtmp29)
  %16 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 15)
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %nums, i32 0, i32 2
  %retdrop.data = load ptr, ptr %retdrop.data.ptr, align 8
  %retdrop.isnull = icmp eq ptr %retdrop.data, null
  br i1 %retdrop.isnull, label %retdrop.done, label %retdrop.free

retdrop.free:                                     ; preds = %ptr.null.ok
  call void @free(ptr %retdrop.data)
  store ptr null, ptr %retdrop.data.ptr, align 8
  store i64 0, ptr %retdrop.len.ptr, align 8
  store i64 0, ptr %retdrop.cap.ptr, align 8
  br label %retdrop.done

retdrop.done:                                     ; preds = %retdrop.free, %ptr.null.ok
  %retdrop.data.ptr30 = getelementptr inbounds { ptr, i64, i64 }, ptr %words, i32 0, i32 0
  %retdrop.len.ptr31 = getelementptr inbounds { ptr, i64, i64 }, ptr %words, i32 0, i32 1
  %retdrop.cap.ptr32 = getelementptr inbounds { ptr, i64, i64 }, ptr %words, i32 0, i32 2
  %retdrop.data33 = load ptr, ptr %retdrop.data.ptr30, align 8
  %retdrop.isnull34 = icmp eq ptr %retdrop.data33, null
  br i1 %retdrop.isnull34, label %retdrop.done36, label %retdrop.free35

retdrop.free35:                                   ; preds = %retdrop.done
  call void @free(ptr %retdrop.data33)
  store ptr null, ptr %retdrop.data.ptr30, align 8
  store i64 0, ptr %retdrop.len.ptr31, align 8
  store i64 0, ptr %retdrop.cap.ptr32, align 8
  br label %retdrop.done36

retdrop.done36:                                   ; preds = %retdrop.free35, %retdrop.done
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare i64 @strlen(ptr)

declare i64 @write(i32, ptr, i64)

declare void @abort()

declare i32 @strcmp(ptr, ptr)

declare ptr @malloc(i64)

declare void @free(ptr)

declare ptr @memcpy(ptr, ptr, i64)

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.sadd.with.overflow.i64(i64, i64) #2

declare ptr @realloc(ptr, i64)

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i64, i1 } @llvm.uadd.with.overflow.i64(i64, i64) #2

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
