; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Token = type { i32, ptr }

@gstr = private unnamed_addr constant [63 x i8] c"stobx runtime panic: string index out of bounds (null string)\0A\00"
@gstr.1 = private unnamed_addr constant [49 x i8] c"stobx runtime panic: string index out of bounds\0A\00"
@gstr.2 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.3 = private unnamed_addr constant [1 x i8] zeroinitializer
@fmt.str = private constant [4 x i8] c"%s\0A\00"
@gstr.4 = private unnamed_addr constant [2 x i8] c"+\00"
@gstr.5 = private unnamed_addr constant [4 x i8] c"END\00"
@gstr.6 = private unnamed_addr constant [7 x i8] c"5 + 12\00"

; Function Attrs: sspstrong
define %Token @makeToken(i32 %kind, ptr %text) #0 {
entry:
  %Token.lit = alloca %Token, align 8
  %t = alloca %Token, align 8
  %text.addr = alloca ptr, align 8
  %kind.addr = alloca i32, align 4
  store i32 %kind, ptr %kind.addr, align 4
  store ptr %text, ptr %text.addr, align 8
  store %Token zeroinitializer, ptr %Token.lit, align 8
  %loadtmp = load i32, ptr %kind.addr, align 4
  %kind.lit.ptr = getelementptr inbounds %Token, ptr %Token.lit, i32 0, i32 0
  store i32 %loadtmp, ptr %kind.lit.ptr, align 4
  %loadtmp1 = load ptr, ptr %text.addr, align 8
  %text.lit.ptr = getelementptr inbounds %Token, ptr %Token.lit, i32 0, i32 1
  store ptr %loadtmp1, ptr %text.lit.ptr, align 8
  %Token.lit.val = load %Token, ptr %Token.lit, align 8
  store %Token %Token.lit.val, ptr %t, align 8
  %loadtmp2 = load %Token, ptr %t, align 8
  ret %Token %loadtmp2

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define void @tokenize(ptr %code) #0 {
entry:
  %t107 = alloca %Token, align 8
  %t90 = alloca %Token, align 8
  %t = alloca %Token, align 8
  %text = alloca ptr, align 8
  %start = alloca i32, align 4
  %c = alloca i8, align 1
  %i = alloca i32, align 4
  %code.addr = alloca ptr, align 8
  store ptr %code, ptr %code.addr, align 8
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %if.end, %entry
  %loadtmp = load i32, ptr %i, align 4
  %loadtmp1 = load ptr, ptr %code.addr, align 8
  %len.isnull = icmp eq ptr %loadtmp1, null
  br i1 %len.isnull, label %len.null, label %len.nonnull

while.body:                                       ; preds = %len.merge
  %loadtmp2 = load ptr, ptr %code.addr, align 8
  %loadtmp3 = load i32, ptr %i, align 4
  %zext4 = zext i32 %loadtmp3 to i64
  %str.idx.isnull = icmp eq ptr %loadtmp2, null
  br i1 %str.idx.isnull, label %str.idx.nullfail, label %str.idx.checklen

while.exit:                                       ; preds = %len.merge
  %calltmp108 = call %Token @makeToken(i32 2, ptr @gstr.5)
  store %Token %calltmp108, ptr %t107, align 8
  %field.ptr109 = getelementptr inbounds %Token, ptr %t107, i32 0, i32 1
  %loadtmp110 = load ptr, ptr %field.ptr109, align 8
  %0 = icmp eq ptr %loadtmp110, null
  %print.str.safe111 = select i1 %0, ptr @gstr.3, ptr %loadtmp110
  %1 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr %print.str.safe111)
  ret void

len.null:                                         ; preds = %while.cond
  br label %len.merge

len.nonnull:                                      ; preds = %while.cond
  %len.call = call i64 @strlen(ptr %loadtmp1)
  br label %len.merge

len.merge:                                        ; preds = %len.nonnull, %len.null
  %len.res = phi i64 [ 0, %len.null ], [ %len.call, %len.nonnull ]
  %zext = zext i32 %loadtmp to i64
  %ult = icmp ult i64 %zext, %len.res
  br i1 %ult, label %while.body, label %while.exit

str.idx.nullfail:                                 ; preds = %while.body
  %2 = call i64 @write(i32 2, ptr @gstr, i64 62)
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
  %str.idx.ge0 = icmp sge i64 %zext4, 0
  %str.idx.ltlen = icmp ult i64 %zext4, %str.safelen
  %str.idx.inbounds = and i1 %str.idx.ge0, %str.idx.ltlen
  br i1 %str.idx.inbounds, label %str.idx.ok, label %str.idx.fail

str.idx.fail:                                     ; preds = %str.len.merge
  %3 = call i64 @write(i32 2, ptr @gstr.1, i64 48)
  call void @abort() #3
  unreachable

str.idx.ok:                                       ; preds = %str.len.merge
  %str.idx.ptr = getelementptr i8, ptr %loadtmp2, i64 %zext4
  %str.idx.val = load i8, ptr %str.idx.ptr, align 1
  store i8 %str.idx.val, ptr %c, align 1
  %loadtmp5 = load i8, ptr %c, align 1
  %eq = icmp eq i8 %loadtmp5, 32
  br i1 %eq, label %if.then, label %if.else

if.then:                                          ; preds = %str.idx.ok
  %loadtmp6 = load i32, ptr %i, align 4
  %add.ov.res = call { i32, i1 } @llvm.uadd.with.overflow.i32(i32 %loadtmp6, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

if.else:                                          ; preds = %str.idx.ok
  %loadtmp7 = load i8, ptr %c, align 1
  %uge = icmp uge i8 %loadtmp7, 48
  br i1 %uge, label %land.rhs, label %land.end

if.end:                                           ; preds = %if.end11, %add.ov.ok
  br label %while.cond

add.ov.fail:                                      ; preds = %if.then
  %4 = call i64 @write(i32 2, ptr @gstr.2, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %if.then
  store i32 %add.val, ptr %i, align 4
  br label %if.end

land.rhs:                                         ; preds = %if.else
  %loadtmp8 = load i8, ptr %c, align 1
  %ule = icmp ule i8 %loadtmp8, 57
  br label %land.end

land.end:                                         ; preds = %land.rhs, %if.else
  %land.val = phi i1 [ false, %if.else ], [ %ule, %land.rhs ]
  br i1 %land.val, label %if.then9, label %if.else10

if.then9:                                         ; preds = %land.end
  %loadtmp12 = load i32, ptr %i, align 4
  store i32 %loadtmp12, ptr %start, align 4
  br label %while.cond13

if.else10:                                        ; preds = %land.end
  %loadtmp85 = load i8, ptr %c, align 1
  %eq86 = icmp eq i8 %loadtmp85, 43
  br i1 %eq86, label %if.then87, label %if.else88

if.end11:                                         ; preds = %if.end89, %slice.done
  br label %if.end

while.cond13:                                     ; preds = %add.ov.ok77, %if.then9
  %loadtmp16 = load i32, ptr %i, align 4
  %loadtmp17 = load ptr, ptr %code.addr, align 8
  %len.isnull18 = icmp eq ptr %loadtmp17, null
  br i1 %len.isnull18, label %len.null19, label %len.nonnull20

while.body14:                                     ; preds = %land.end50
  %loadtmp72 = load i32, ptr %i, align 4
  %add.ov.res73 = call { i32, i1 } @llvm.uadd.with.overflow.i32(i32 %loadtmp72, i32 1)
  %add.val74 = extractvalue { i32, i1 } %add.ov.res73, 0
  %add.ov.flag75 = extractvalue { i32, i1 } %add.ov.res73, 1
  br i1 %add.ov.flag75, label %add.ov.fail76, label %add.ov.ok77

while.exit15:                                     ; preds = %land.end50
  %loadtmp78 = load ptr, ptr %code.addr, align 8
  %loadtmp79 = load i32, ptr %start, align 4
  %loadtmp80 = load i32, ptr %i, align 4
  %zext81 = zext i32 %loadtmp79 to i64
  %zext82 = zext i32 %loadtmp80 to i64
  %slice.isnull = icmp eq ptr %loadtmp78, null
  br i1 %slice.isnull, label %slice.null, label %slice.nonnull

len.null19:                                       ; preds = %while.cond13
  br label %len.merge21

len.nonnull20:                                    ; preds = %while.cond13
  %len.call22 = call i64 @strlen(ptr %loadtmp17)
  br label %len.merge21

len.merge21:                                      ; preds = %len.nonnull20, %len.null19
  %len.res23 = phi i64 [ 0, %len.null19 ], [ %len.call22, %len.nonnull20 ]
  %zext24 = zext i32 %loadtmp16 to i64
  %ult25 = icmp ult i64 %zext24, %len.res23
  br i1 %ult25, label %land.rhs26, label %land.end27

land.rhs26:                                       ; preds = %len.merge21
  %loadtmp28 = load ptr, ptr %code.addr, align 8
  %loadtmp29 = load i32, ptr %i, align 4
  %zext30 = zext i32 %loadtmp29 to i64
  %str.idx.isnull31 = icmp eq ptr %loadtmp28, null
  br i1 %str.idx.isnull31, label %str.idx.nullfail32, label %str.idx.checklen33

land.end27:                                       ; preds = %str.idx.ok44, %len.merge21
  %land.val48 = phi i1 [ false, %len.merge21 ], [ %uge47, %str.idx.ok44 ]
  br i1 %land.val48, label %land.rhs49, label %land.end50

str.idx.nullfail32:                               ; preds = %land.rhs26
  %5 = call i64 @write(i32 2, ptr @gstr, i64 62)
  call void @abort() #3
  unreachable

str.idx.checklen33:                               ; preds = %land.rhs26
  %str.isnull34 = icmp eq ptr %loadtmp28, null
  br i1 %str.isnull34, label %str.len.null35, label %str.len.nonnull36

str.len.null35:                                   ; preds = %str.idx.checklen33
  br label %str.len.merge37

str.len.nonnull36:                                ; preds = %str.idx.checklen33
  %str.len.call38 = call i64 @strlen(ptr %loadtmp28)
  br label %str.len.merge37

str.len.merge37:                                  ; preds = %str.len.nonnull36, %str.len.null35
  %str.safelen39 = phi i64 [ 0, %str.len.null35 ], [ %str.len.call38, %str.len.nonnull36 ]
  %str.idx.ge040 = icmp sge i64 %zext30, 0
  %str.idx.ltlen41 = icmp ult i64 %zext30, %str.safelen39
  %str.idx.inbounds42 = and i1 %str.idx.ge040, %str.idx.ltlen41
  br i1 %str.idx.inbounds42, label %str.idx.ok44, label %str.idx.fail43

str.idx.fail43:                                   ; preds = %str.len.merge37
  %6 = call i64 @write(i32 2, ptr @gstr.1, i64 48)
  call void @abort() #3
  unreachable

str.idx.ok44:                                     ; preds = %str.len.merge37
  %str.idx.ptr45 = getelementptr i8, ptr %loadtmp28, i64 %zext30
  %str.idx.val46 = load i8, ptr %str.idx.ptr45, align 1
  %uge47 = icmp uge i8 %str.idx.val46, 48
  br label %land.end27

land.rhs49:                                       ; preds = %land.end27
  %loadtmp51 = load ptr, ptr %code.addr, align 8
  %loadtmp52 = load i32, ptr %i, align 4
  %zext53 = zext i32 %loadtmp52 to i64
  %str.idx.isnull54 = icmp eq ptr %loadtmp51, null
  br i1 %str.idx.isnull54, label %str.idx.nullfail55, label %str.idx.checklen56

land.end50:                                       ; preds = %str.idx.ok67, %land.end27
  %land.val71 = phi i1 [ false, %land.end27 ], [ %ule70, %str.idx.ok67 ]
  br i1 %land.val71, label %while.body14, label %while.exit15

str.idx.nullfail55:                               ; preds = %land.rhs49
  %7 = call i64 @write(i32 2, ptr @gstr, i64 62)
  call void @abort() #3
  unreachable

str.idx.checklen56:                               ; preds = %land.rhs49
  %str.isnull57 = icmp eq ptr %loadtmp51, null
  br i1 %str.isnull57, label %str.len.null58, label %str.len.nonnull59

str.len.null58:                                   ; preds = %str.idx.checklen56
  br label %str.len.merge60

str.len.nonnull59:                                ; preds = %str.idx.checklen56
  %str.len.call61 = call i64 @strlen(ptr %loadtmp51)
  br label %str.len.merge60

str.len.merge60:                                  ; preds = %str.len.nonnull59, %str.len.null58
  %str.safelen62 = phi i64 [ 0, %str.len.null58 ], [ %str.len.call61, %str.len.nonnull59 ]
  %str.idx.ge063 = icmp sge i64 %zext53, 0
  %str.idx.ltlen64 = icmp ult i64 %zext53, %str.safelen62
  %str.idx.inbounds65 = and i1 %str.idx.ge063, %str.idx.ltlen64
  br i1 %str.idx.inbounds65, label %str.idx.ok67, label %str.idx.fail66

str.idx.fail66:                                   ; preds = %str.len.merge60
  %8 = call i64 @write(i32 2, ptr @gstr.1, i64 48)
  call void @abort() #3
  unreachable

str.idx.ok67:                                     ; preds = %str.len.merge60
  %str.idx.ptr68 = getelementptr i8, ptr %loadtmp51, i64 %zext53
  %str.idx.val69 = load i8, ptr %str.idx.ptr68, align 1
  %ule70 = icmp ule i8 %str.idx.val69, 57
  br label %land.end50

add.ov.fail76:                                    ; preds = %while.body14
  %9 = call i64 @write(i32 2, ptr @gstr.2, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok77:                                      ; preds = %while.body14
  store i32 %add.val74, ptr %i, align 4
  br label %while.cond13

slice.null:                                       ; preds = %while.exit15
  br label %slice.merge

slice.nonnull:                                    ; preds = %while.exit15
  %slice.strlen = call i64 @strlen(ptr %loadtmp78)
  br label %slice.merge

slice.merge:                                      ; preds = %slice.nonnull, %slice.null
  %slice.totallen = phi i64 [ 0, %slice.null ], [ %slice.strlen, %slice.nonnull ]
  %10 = icmp ugt i64 %zext82, %slice.totallen
  %slice.end = select i1 %10, i64 %slice.totallen, i64 %zext82
  %11 = icmp ugt i64 %zext81, %slice.end
  %slice.start = select i1 %11, i64 %slice.end, i64 %zext81
  %slice.len = sub i64 %slice.end, %slice.start
  %slice.alloc = add i64 %slice.len, 1
  %slice.buf = call ptr @malloc(i64 %slice.alloc)
  %slice.hasbytes = icmp ugt i64 %slice.len, 0
  br i1 %slice.hasbytes, label %slice.copy, label %slice.done

slice.copy:                                       ; preds = %slice.merge
  %slice.src = getelementptr i8, ptr %loadtmp78, i64 %slice.start
  %12 = call ptr @memcpy(ptr %slice.buf, ptr %slice.src, i64 %slice.len)
  br label %slice.done

slice.done:                                       ; preds = %slice.copy, %slice.merge
  %slice.term = getelementptr i8, ptr %slice.buf, i64 %slice.len
  store i8 0, ptr %slice.term, align 1
  store ptr %slice.buf, ptr %text, align 8
  %loadtmp83 = load ptr, ptr %text, align 8
  %calltmp = call %Token @makeToken(i32 0, ptr %loadtmp83)
  store %Token %calltmp, ptr %t, align 8
  %field.ptr = getelementptr inbounds %Token, ptr %t, i32 0, i32 1
  %loadtmp84 = load ptr, ptr %field.ptr, align 8
  %13 = icmp eq ptr %loadtmp84, null
  %print.str.safe = select i1 %13, ptr @gstr.3, ptr %loadtmp84
  %14 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr %print.str.safe)
  br label %if.end11

if.then87:                                        ; preds = %if.else10
  %calltmp91 = call %Token @makeToken(i32 1, ptr @gstr.4)
  store %Token %calltmp91, ptr %t90, align 8
  %field.ptr92 = getelementptr inbounds %Token, ptr %t90, i32 0, i32 1
  %loadtmp93 = load ptr, ptr %field.ptr92, align 8
  %15 = icmp eq ptr %loadtmp93, null
  %print.str.safe94 = select i1 %15, ptr @gstr.3, ptr %loadtmp93
  %16 = call i32 (ptr, ...) @printf(ptr @fmt.str, ptr %print.str.safe94)
  %loadtmp95 = load i32, ptr %i, align 4
  %add.ov.res96 = call { i32, i1 } @llvm.uadd.with.overflow.i32(i32 %loadtmp95, i32 1)
  %add.val97 = extractvalue { i32, i1 } %add.ov.res96, 0
  %add.ov.flag98 = extractvalue { i32, i1 } %add.ov.res96, 1
  br i1 %add.ov.flag98, label %add.ov.fail99, label %add.ov.ok100

if.else88:                                        ; preds = %if.else10
  %loadtmp101 = load i32, ptr %i, align 4
  %add.ov.res102 = call { i32, i1 } @llvm.uadd.with.overflow.i32(i32 %loadtmp101, i32 1)
  %add.val103 = extractvalue { i32, i1 } %add.ov.res102, 0
  %add.ov.flag104 = extractvalue { i32, i1 } %add.ov.res102, 1
  br i1 %add.ov.flag104, label %add.ov.fail105, label %add.ov.ok106

if.end89:                                         ; preds = %add.ov.ok106, %add.ov.ok100
  br label %if.end11

add.ov.fail99:                                    ; preds = %if.then87
  %17 = call i64 @write(i32 2, ptr @gstr.2, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok100:                                     ; preds = %if.then87
  store i32 %add.val97, ptr %i, align 4
  br label %if.end89

add.ov.fail105:                                   ; preds = %if.else88
  %18 = call i64 @write(i32 2, ptr @gstr.2, i64 47)
  call void @abort() #3
  unreachable

add.ov.ok106:                                     ; preds = %if.else88
  store i32 %add.val103, ptr %i, align 4
  br label %if.end89
}

define i32 @main() #1 {
entry:
  call void @tokenize(ptr @gstr.6)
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
declare { i32, i1 } @llvm.uadd.with.overflow.i32(i32, i32) #2

declare i32 @printf(ptr, ...)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
