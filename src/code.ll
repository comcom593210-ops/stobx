; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-linux-gnu"

%Bag = type { { ptr, i64, i64 } }

@fmt.u64 = private constant [6 x i8] c"%llu\0A\00"
@gstr = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@fmt.i64 = private constant [6 x i8] c"%lld\0A\00"

define i32 @main() #0 {
entry:
  %w = alloca ptr, align 8
  %r = alloca ptr, align 8
  %x = alloca i32, align 4
  %list.tmp163 = alloca { ptr, i64, i64 }, align 8
  %Bag.lit138 = alloca %Bag, align 8
  %bag2 = alloca %Bag, align 8
  %xs2 = alloca { ptr, i64, i64 }, align 8
  %Bag.lit = alloca %Bag, align 8
  %bag1 = alloca %Bag, align 8
  %xs1 = alloca { ptr, i64, i64 }, align 8
  %list.tmp94 = alloca { ptr, i64, i64 }, align 8
  %list.tmp66 = alloca { ptr, i64, i64 }, align 8
  %list.tmp = alloca { ptr, i64, i64 }, align 8
  %b = alloca { ptr, i64, i64 }, align 8
  %a = alloca { ptr, i64, i64 }, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %a, align 8
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %list.len = load i64, ptr %list.len.ptr, align 8
  %list.cap = load i64, ptr %list.cap.ptr, align 8
  %list.grow = icmp uge i64 %list.len, %list.cap
  br i1 %list.grow, label %list.grow.bb, label %list.after.grow

list.grow.bb:                                     ; preds = %entry
  %0 = icmp eq i64 %list.cap, 0
  %1 = mul i64 %list.cap, 2
  %list.newcap = select i1 %0, i64 4, i64 %1
  %list.bytes = mul i64 %list.newcap, 4
  %list.olddata = load ptr, ptr %list.data.ptr, align 8
  %list.newdata = call ptr @realloc(ptr %list.olddata, i64 %list.bytes)
  store ptr %list.newdata, ptr %list.data.ptr, align 8
  store i64 %list.newcap, ptr %list.cap.ptr, align 8
  br label %list.after.grow

list.after.grow:                                  ; preds = %list.grow.bb, %entry
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.push.ptr = getelementptr i32, ptr %list.data, i64 %list.len
  store i32 1, ptr %list.push.ptr, align 4
  %2 = add i64 %list.len, 1
  store i64 %2, ptr %list.len.ptr, align 8
  %list.data.ptr1 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %list.len.ptr2 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %list.cap.ptr3 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %list.len4 = load i64, ptr %list.len.ptr2, align 8
  %list.cap5 = load i64, ptr %list.cap.ptr3, align 8
  %list.grow6 = icmp uge i64 %list.len4, %list.cap5
  br i1 %list.grow6, label %list.grow.bb7, label %list.after.grow8

list.grow.bb7:                                    ; preds = %list.after.grow
  %3 = icmp eq i64 %list.cap5, 0
  %4 = mul i64 %list.cap5, 2
  %list.newcap9 = select i1 %3, i64 4, i64 %4
  %list.bytes10 = mul i64 %list.newcap9, 4
  %list.olddata11 = load ptr, ptr %list.data.ptr1, align 8
  %list.newdata12 = call ptr @realloc(ptr %list.olddata11, i64 %list.bytes10)
  store ptr %list.newdata12, ptr %list.data.ptr1, align 8
  store i64 %list.newcap9, ptr %list.cap.ptr3, align 8
  br label %list.after.grow8

list.after.grow8:                                 ; preds = %list.grow.bb7, %list.after.grow
  %list.data13 = load ptr, ptr %list.data.ptr1, align 8
  %list.push.ptr14 = getelementptr i32, ptr %list.data13, i64 %list.len4
  store i32 2, ptr %list.push.ptr14, align 4
  %5 = add i64 %list.len4, 1
  store i64 %5, ptr %list.len.ptr2, align 8
  %list.data.ptr15 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %list.len.ptr16 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %list.cap.ptr17 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %list.len18 = load i64, ptr %list.len.ptr16, align 8
  %list.cap19 = load i64, ptr %list.cap.ptr17, align 8
  %list.grow20 = icmp uge i64 %list.len18, %list.cap19
  br i1 %list.grow20, label %list.grow.bb21, label %list.after.grow22

list.grow.bb21:                                   ; preds = %list.after.grow8
  %6 = icmp eq i64 %list.cap19, 0
  %7 = mul i64 %list.cap19, 2
  %list.newcap23 = select i1 %6, i64 4, i64 %7
  %list.bytes24 = mul i64 %list.newcap23, 4
  %list.olddata25 = load ptr, ptr %list.data.ptr15, align 8
  %list.newdata26 = call ptr @realloc(ptr %list.olddata25, i64 %list.bytes24)
  store ptr %list.newdata26, ptr %list.data.ptr15, align 8
  store i64 %list.newcap23, ptr %list.cap.ptr17, align 8
  br label %list.after.grow22

list.after.grow22:                                ; preds = %list.grow.bb21, %list.after.grow8
  %list.data27 = load ptr, ptr %list.data.ptr15, align 8
  %list.push.ptr28 = getelementptr i32, ptr %list.data27, i64 %list.len18
  store i32 3, ptr %list.push.ptr28, align 4
  %8 = add i64 %list.len18, 1
  store i64 %8, ptr %list.len.ptr16, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %b, align 8
  %list.data.ptr29 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 0
  %list.len.ptr30 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 1
  %list.cap.ptr31 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 2
  %list.len32 = load i64, ptr %list.len.ptr30, align 8
  %list.cap33 = load i64, ptr %list.cap.ptr31, align 8
  %list.grow34 = icmp uge i64 %list.len32, %list.cap33
  br i1 %list.grow34, label %list.grow.bb35, label %list.after.grow36

list.grow.bb35:                                   ; preds = %list.after.grow22
  %9 = icmp eq i64 %list.cap33, 0
  %10 = mul i64 %list.cap33, 2
  %list.newcap37 = select i1 %9, i64 4, i64 %10
  %list.bytes38 = mul i64 %list.newcap37, 4
  %list.olddata39 = load ptr, ptr %list.data.ptr29, align 8
  %list.newdata40 = call ptr @realloc(ptr %list.olddata39, i64 %list.bytes38)
  store ptr %list.newdata40, ptr %list.data.ptr29, align 8
  store i64 %list.newcap37, ptr %list.cap.ptr31, align 8
  br label %list.after.grow36

list.after.grow36:                                ; preds = %list.grow.bb35, %list.after.grow22
  %list.data41 = load ptr, ptr %list.data.ptr29, align 8
  %list.push.ptr42 = getelementptr i32, ptr %list.data41, i64 %list.len32
  store i32 4, ptr %list.push.ptr42, align 4
  %11 = add i64 %list.len32, 1
  store i64 %11, ptr %list.len.ptr30, align 8
  %list.data.ptr43 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 0
  %list.len.ptr44 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 1
  %list.cap.ptr45 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 2
  %list.len46 = load i64, ptr %list.len.ptr44, align 8
  %list.cap47 = load i64, ptr %list.cap.ptr45, align 8
  %list.grow48 = icmp uge i64 %list.len46, %list.cap47
  br i1 %list.grow48, label %list.grow.bb49, label %list.after.grow50

list.grow.bb49:                                   ; preds = %list.after.grow36
  %12 = icmp eq i64 %list.cap47, 0
  %13 = mul i64 %list.cap47, 2
  %list.newcap51 = select i1 %12, i64 4, i64 %13
  %list.bytes52 = mul i64 %list.newcap51, 4
  %list.olddata53 = load ptr, ptr %list.data.ptr43, align 8
  %list.newdata54 = call ptr @realloc(ptr %list.olddata53, i64 %list.bytes52)
  store ptr %list.newdata54, ptr %list.data.ptr43, align 8
  store i64 %list.newcap51, ptr %list.cap.ptr45, align 8
  br label %list.after.grow50

list.after.grow50:                                ; preds = %list.grow.bb49, %list.after.grow36
  %list.data55 = load ptr, ptr %list.data.ptr43, align 8
  %list.push.ptr56 = getelementptr i32, ptr %list.data55, i64 %list.len46
  store i32 5, ptr %list.push.ptr56, align 4
  %14 = add i64 %list.len46, 1
  store i64 %14, ptr %list.len.ptr44, align 8
  %loadtmp = load { ptr, i64, i64 }, ptr %b, align 8
  %assigndrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %assigndrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %assigndrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %assigndrop.data = load ptr, ptr %assigndrop.data.ptr, align 8
  %assigndrop.isnull = icmp eq ptr %assigndrop.data, null
  br i1 %assigndrop.isnull, label %assigndrop.done, label %assigndrop.free

assigndrop.free:                                  ; preds = %list.after.grow50
  call void @free(ptr %assigndrop.data)
  store ptr null, ptr %assigndrop.data.ptr, align 8
  store i64 0, ptr %assigndrop.len.ptr, align 8
  store i64 0, ptr %assigndrop.cap.ptr, align 8
  br label %assigndrop.done

assigndrop.done:                                  ; preds = %assigndrop.free, %list.after.grow50
  store { ptr, i64, i64 } %loadtmp, ptr %a, align 8
  %move.zero.data = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 0
  %move.zero.len = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 1
  %move.zero.cap = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 2
  store ptr null, ptr %move.zero.data, align 8
  store i64 0, ptr %move.zero.len, align 8
  store i64 0, ptr %move.zero.cap, align 8
  %list.data.ptr57 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %list.len.ptr58 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %list.cap.ptr59 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %list.len60 = load i64, ptr %list.len.ptr58, align 8
  %15 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %list.len60)
  %loadtmp61 = load { ptr, i64, i64 }, ptr %a, align 8
  store { ptr, i64, i64 } %loadtmp61, ptr %list.tmp, align 8
  %list.data.ptr62 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp, i32 0, i32 0
  %list.data63 = load ptr, ptr %list.data.ptr62, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data63, i64 0
  %loadtmp64 = load i32, ptr %list.elem.ptr, align 4
  %u.zext = zext i32 %loadtmp64 to i64
  %16 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext)
  %loadtmp65 = load { ptr, i64, i64 }, ptr %a, align 8
  store { ptr, i64, i64 } %loadtmp65, ptr %list.tmp66, align 8
  %list.data.ptr67 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp66, i32 0, i32 0
  %list.data68 = load ptr, ptr %list.data.ptr67, align 8
  %list.elem.ptr69 = getelementptr i32, ptr %list.data68, i64 1
  %loadtmp70 = load i32, ptr %list.elem.ptr69, align 4
  %u.zext71 = zext i32 %loadtmp70 to i64
  %17 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext71)
  %assigndrop.data.ptr72 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %assigndrop.len.ptr73 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %assigndrop.cap.ptr74 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %assigndrop.data75 = load ptr, ptr %assigndrop.data.ptr72, align 8
  %assigndrop.isnull76 = icmp eq ptr %assigndrop.data75, null
  br i1 %assigndrop.isnull76, label %assigndrop.done78, label %assigndrop.free77

assigndrop.free77:                                ; preds = %assigndrop.done
  call void @free(ptr %assigndrop.data75)
  store ptr null, ptr %assigndrop.data.ptr72, align 8
  store i64 0, ptr %assigndrop.len.ptr73, align 8
  store i64 0, ptr %assigndrop.cap.ptr74, align 8
  br label %assigndrop.done78

assigndrop.done78:                                ; preds = %assigndrop.free77, %assigndrop.done
  store { ptr, i64, i64 } zeroinitializer, ptr %a, align 8
  %list.data.ptr79 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %list.len.ptr80 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %list.cap.ptr81 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %list.len82 = load i64, ptr %list.len.ptr80, align 8
  %list.cap83 = load i64, ptr %list.cap.ptr81, align 8
  %list.grow84 = icmp uge i64 %list.len82, %list.cap83
  br i1 %list.grow84, label %list.grow.bb85, label %list.after.grow86

list.grow.bb85:                                   ; preds = %assigndrop.done78
  %18 = icmp eq i64 %list.cap83, 0
  %19 = mul i64 %list.cap83, 2
  %list.newcap87 = select i1 %18, i64 4, i64 %19
  %list.bytes88 = mul i64 %list.newcap87, 4
  %list.olddata89 = load ptr, ptr %list.data.ptr79, align 8
  %list.newdata90 = call ptr @realloc(ptr %list.olddata89, i64 %list.bytes88)
  store ptr %list.newdata90, ptr %list.data.ptr79, align 8
  store i64 %list.newcap87, ptr %list.cap.ptr81, align 8
  br label %list.after.grow86

list.after.grow86:                                ; preds = %list.grow.bb85, %assigndrop.done78
  %list.data91 = load ptr, ptr %list.data.ptr79, align 8
  %list.push.ptr92 = getelementptr i32, ptr %list.data91, i64 %list.len82
  store i32 99, ptr %list.push.ptr92, align 4
  %20 = add i64 %list.len82, 1
  store i64 %20, ptr %list.len.ptr80, align 8
  %loadtmp93 = load { ptr, i64, i64 }, ptr %a, align 8
  store { ptr, i64, i64 } %loadtmp93, ptr %list.tmp94, align 8
  %list.data.ptr95 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp94, i32 0, i32 0
  %list.data96 = load ptr, ptr %list.data.ptr95, align 8
  %list.elem.ptr97 = getelementptr i32, ptr %list.data96, i64 0
  %loadtmp98 = load i32, ptr %list.elem.ptr97, align 4
  %u.zext99 = zext i32 %loadtmp98 to i64
  %21 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext99)
  store { ptr, i64, i64 } zeroinitializer, ptr %xs1, align 8
  %list.data.ptr100 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 0
  %list.len.ptr101 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 1
  %list.cap.ptr102 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 2
  %list.len103 = load i64, ptr %list.len.ptr101, align 8
  %list.cap104 = load i64, ptr %list.cap.ptr102, align 8
  %list.grow105 = icmp uge i64 %list.len103, %list.cap104
  br i1 %list.grow105, label %list.grow.bb106, label %list.after.grow107

list.grow.bb106:                                  ; preds = %list.after.grow86
  %22 = icmp eq i64 %list.cap104, 0
  %23 = mul i64 %list.cap104, 2
  %list.newcap108 = select i1 %22, i64 4, i64 %23
  %list.bytes109 = mul i64 %list.newcap108, 4
  %list.olddata110 = load ptr, ptr %list.data.ptr100, align 8
  %list.newdata111 = call ptr @realloc(ptr %list.olddata110, i64 %list.bytes109)
  store ptr %list.newdata111, ptr %list.data.ptr100, align 8
  store i64 %list.newcap108, ptr %list.cap.ptr102, align 8
  br label %list.after.grow107

list.after.grow107:                               ; preds = %list.grow.bb106, %list.after.grow86
  %list.data112 = load ptr, ptr %list.data.ptr100, align 8
  %list.push.ptr113 = getelementptr i32, ptr %list.data112, i64 %list.len103
  store i32 10, ptr %list.push.ptr113, align 4
  %24 = add i64 %list.len103, 1
  store i64 %24, ptr %list.len.ptr101, align 8
  store %Bag zeroinitializer, ptr %Bag.lit, align 8
  %loadtmp114 = load { ptr, i64, i64 }, ptr %xs1, align 8
  %items.lit.ptr = getelementptr inbounds %Bag, ptr %Bag.lit, i32 0, i32 0
  store { ptr, i64, i64 } %loadtmp114, ptr %items.lit.ptr, align 8
  %move.zero.data115 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 0
  %move.zero.len116 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 1
  %move.zero.cap117 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 2
  store ptr null, ptr %move.zero.data115, align 8
  store i64 0, ptr %move.zero.len116, align 8
  store i64 0, ptr %move.zero.cap117, align 8
  %move.zero.data118 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 0
  %move.zero.len119 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 1
  %move.zero.cap120 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 2
  store ptr null, ptr %move.zero.data118, align 8
  store i64 0, ptr %move.zero.len119, align 8
  store i64 0, ptr %move.zero.cap120, align 8
  %move.zero.data121 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 0
  %move.zero.len122 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 1
  %move.zero.cap123 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 2
  store ptr null, ptr %move.zero.data121, align 8
  store i64 0, ptr %move.zero.len122, align 8
  store i64 0, ptr %move.zero.cap123, align 8
  %Bag.lit.val = load %Bag, ptr %Bag.lit, align 8
  store %Bag %Bag.lit.val, ptr %bag1, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %xs2, align 8
  %list.data.ptr124 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 0
  %list.len.ptr125 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 1
  %list.cap.ptr126 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 2
  %list.len127 = load i64, ptr %list.len.ptr125, align 8
  %list.cap128 = load i64, ptr %list.cap.ptr126, align 8
  %list.grow129 = icmp uge i64 %list.len127, %list.cap128
  br i1 %list.grow129, label %list.grow.bb130, label %list.after.grow131

list.grow.bb130:                                  ; preds = %list.after.grow107
  %25 = icmp eq i64 %list.cap128, 0
  %26 = mul i64 %list.cap128, 2
  %list.newcap132 = select i1 %25, i64 4, i64 %26
  %list.bytes133 = mul i64 %list.newcap132, 4
  %list.olddata134 = load ptr, ptr %list.data.ptr124, align 8
  %list.newdata135 = call ptr @realloc(ptr %list.olddata134, i64 %list.bytes133)
  store ptr %list.newdata135, ptr %list.data.ptr124, align 8
  store i64 %list.newcap132, ptr %list.cap.ptr126, align 8
  br label %list.after.grow131

list.after.grow131:                               ; preds = %list.grow.bb130, %list.after.grow107
  %list.data136 = load ptr, ptr %list.data.ptr124, align 8
  %list.push.ptr137 = getelementptr i32, ptr %list.data136, i64 %list.len127
  store i32 77, ptr %list.push.ptr137, align 4
  %27 = add i64 %list.len127, 1
  store i64 %27, ptr %list.len.ptr125, align 8
  store %Bag zeroinitializer, ptr %Bag.lit138, align 8
  %loadtmp139 = load { ptr, i64, i64 }, ptr %xs2, align 8
  %items.lit.ptr140 = getelementptr inbounds %Bag, ptr %Bag.lit138, i32 0, i32 0
  store { ptr, i64, i64 } %loadtmp139, ptr %items.lit.ptr140, align 8
  %move.zero.data141 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 0
  %move.zero.len142 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 1
  %move.zero.cap143 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 2
  store ptr null, ptr %move.zero.data141, align 8
  store i64 0, ptr %move.zero.len142, align 8
  store i64 0, ptr %move.zero.cap143, align 8
  %move.zero.data144 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 0
  %move.zero.len145 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 1
  %move.zero.cap146 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 2
  store ptr null, ptr %move.zero.data144, align 8
  store i64 0, ptr %move.zero.len145, align 8
  store i64 0, ptr %move.zero.cap146, align 8
  %move.zero.data147 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 0
  %move.zero.len148 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 1
  %move.zero.cap149 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 2
  store ptr null, ptr %move.zero.data147, align 8
  store i64 0, ptr %move.zero.len148, align 8
  store i64 0, ptr %move.zero.cap149, align 8
  %Bag.lit.val150 = load %Bag, ptr %Bag.lit138, align 8
  store %Bag %Bag.lit.val150, ptr %bag2, align 8
  %loadtmp151 = load %Bag, ptr %bag2, align 8
  %autodrop.field = getelementptr inbounds %Bag, ptr %bag1, i32 0, i32 0
  %assigndrop.data.ptr152 = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field, i32 0, i32 0
  %assigndrop.len.ptr153 = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field, i32 0, i32 1
  %assigndrop.cap.ptr154 = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field, i32 0, i32 2
  %assigndrop.data155 = load ptr, ptr %assigndrop.data.ptr152, align 8
  %assigndrop.isnull156 = icmp eq ptr %assigndrop.data155, null
  br i1 %assigndrop.isnull156, label %assigndrop.done158, label %assigndrop.free157

assigndrop.free157:                               ; preds = %list.after.grow131
  call void @free(ptr %assigndrop.data155)
  store ptr null, ptr %assigndrop.data.ptr152, align 8
  store i64 0, ptr %assigndrop.len.ptr153, align 8
  store i64 0, ptr %assigndrop.cap.ptr154, align 8
  br label %assigndrop.done158

assigndrop.done158:                               ; preds = %assigndrop.free157, %list.after.grow131
  store %Bag %loadtmp151, ptr %bag1, align 8
  %move.zero.field = getelementptr inbounds %Bag, ptr %bag2, i32 0, i32 0
  %move.zero.data159 = getelementptr inbounds { ptr, i64, i64 }, ptr %move.zero.field, i32 0, i32 0
  %move.zero.len160 = getelementptr inbounds { ptr, i64, i64 }, ptr %move.zero.field, i32 0, i32 1
  %move.zero.cap161 = getelementptr inbounds { ptr, i64, i64 }, ptr %move.zero.field, i32 0, i32 2
  store ptr null, ptr %move.zero.data159, align 8
  store i64 0, ptr %move.zero.len160, align 8
  store i64 0, ptr %move.zero.cap161, align 8
  %field.ptr = getelementptr inbounds %Bag, ptr %bag1, i32 0, i32 0
  %loadtmp162 = load { ptr, i64, i64 }, ptr %field.ptr, align 8
  store { ptr, i64, i64 } %loadtmp162, ptr %list.tmp163, align 8
  %list.data.ptr164 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp163, i32 0, i32 0
  %list.data165 = load ptr, ptr %list.data.ptr164, align 8
  %list.elem.ptr166 = getelementptr i32, ptr %list.data165, i64 0
  %loadtmp167 = load i32, ptr %list.elem.ptr166, align 4
  %u.zext168 = zext i32 %loadtmp167 to i64
  %28 = call i32 (ptr, ...) @printf(ptr @fmt.u64, i64 %u.zext168)
  store i32 10, ptr %x, align 4
  store ptr %x, ptr %r, align 8
  %loadtmp169 = load ptr, ptr %r, align 8
  %ptr.isnull = icmp eq ptr %loadtmp169, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

ptr.null.fail:                                    ; preds = %assigndrop.done158
  %29 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #1
  unreachable

ptr.null.ok:                                      ; preds = %assigndrop.done158
  %loadtmp170 = load i32, ptr %loadtmp169, align 4
  %s.sext = sext i32 %loadtmp170 to i64
  %30 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext)
  store i32 20, ptr %x, align 4
  store ptr %x, ptr %w, align 8
  %loadtmp171 = load ptr, ptr %w, align 8
  %ptr.isnull172 = icmp eq ptr %loadtmp171, null
  br i1 %ptr.isnull172, label %ptr.null.fail173, label %ptr.null.ok174

ptr.null.fail173:                                 ; preds = %ptr.null.ok
  %31 = call i64 @write(i32 2, ptr @gstr, i64 46)
  call void @abort() #1
  unreachable

ptr.null.ok174:                                   ; preds = %ptr.null.ok
  %loadtmp175 = load i32, ptr %loadtmp171, align 4
  %s.sext176 = sext i32 %loadtmp175 to i64
  %32 = call i32 (ptr, ...) @printf(ptr @fmt.i64, i64 %s.sext176)
  %autodrop.field177 = getelementptr inbounds %Bag, ptr %bag2, i32 0, i32 0
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field177, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field177, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field177, i32 0, i32 2
  %retdrop.data = load ptr, ptr %retdrop.data.ptr, align 8
  %retdrop.isnull = icmp eq ptr %retdrop.data, null
  br i1 %retdrop.isnull, label %retdrop.done, label %retdrop.free

retdrop.free:                                     ; preds = %ptr.null.ok174
  call void @free(ptr %retdrop.data)
  store ptr null, ptr %retdrop.data.ptr, align 8
  store i64 0, ptr %retdrop.len.ptr, align 8
  store i64 0, ptr %retdrop.cap.ptr, align 8
  br label %retdrop.done

retdrop.done:                                     ; preds = %retdrop.free, %ptr.null.ok174
  %retdrop.data.ptr178 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 0
  %retdrop.len.ptr179 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 1
  %retdrop.cap.ptr180 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs2, i32 0, i32 2
  %retdrop.data181 = load ptr, ptr %retdrop.data.ptr178, align 8
  %retdrop.isnull182 = icmp eq ptr %retdrop.data181, null
  br i1 %retdrop.isnull182, label %retdrop.done184, label %retdrop.free183

retdrop.free183:                                  ; preds = %retdrop.done
  call void @free(ptr %retdrop.data181)
  store ptr null, ptr %retdrop.data.ptr178, align 8
  store i64 0, ptr %retdrop.len.ptr179, align 8
  store i64 0, ptr %retdrop.cap.ptr180, align 8
  br label %retdrop.done184

retdrop.done184:                                  ; preds = %retdrop.free183, %retdrop.done
  %autodrop.field185 = getelementptr inbounds %Bag, ptr %bag1, i32 0, i32 0
  %retdrop.data.ptr186 = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field185, i32 0, i32 0
  %retdrop.len.ptr187 = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field185, i32 0, i32 1
  %retdrop.cap.ptr188 = getelementptr inbounds { ptr, i64, i64 }, ptr %autodrop.field185, i32 0, i32 2
  %retdrop.data189 = load ptr, ptr %retdrop.data.ptr186, align 8
  %retdrop.isnull190 = icmp eq ptr %retdrop.data189, null
  br i1 %retdrop.isnull190, label %retdrop.done192, label %retdrop.free191

retdrop.free191:                                  ; preds = %retdrop.done184
  call void @free(ptr %retdrop.data189)
  store ptr null, ptr %retdrop.data.ptr186, align 8
  store i64 0, ptr %retdrop.len.ptr187, align 8
  store i64 0, ptr %retdrop.cap.ptr188, align 8
  br label %retdrop.done192

retdrop.done192:                                  ; preds = %retdrop.free191, %retdrop.done184
  %retdrop.data.ptr193 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 0
  %retdrop.len.ptr194 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 1
  %retdrop.cap.ptr195 = getelementptr inbounds { ptr, i64, i64 }, ptr %xs1, i32 0, i32 2
  %retdrop.data196 = load ptr, ptr %retdrop.data.ptr193, align 8
  %retdrop.isnull197 = icmp eq ptr %retdrop.data196, null
  br i1 %retdrop.isnull197, label %retdrop.done199, label %retdrop.free198

retdrop.free198:                                  ; preds = %retdrop.done192
  call void @free(ptr %retdrop.data196)
  store ptr null, ptr %retdrop.data.ptr193, align 8
  store i64 0, ptr %retdrop.len.ptr194, align 8
  store i64 0, ptr %retdrop.cap.ptr195, align 8
  br label %retdrop.done199

retdrop.done199:                                  ; preds = %retdrop.free198, %retdrop.done192
  %retdrop.data.ptr200 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 0
  %retdrop.len.ptr201 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 1
  %retdrop.cap.ptr202 = getelementptr inbounds { ptr, i64, i64 }, ptr %b, i32 0, i32 2
  %retdrop.data203 = load ptr, ptr %retdrop.data.ptr200, align 8
  %retdrop.isnull204 = icmp eq ptr %retdrop.data203, null
  br i1 %retdrop.isnull204, label %retdrop.done206, label %retdrop.free205

retdrop.free205:                                  ; preds = %retdrop.done199
  call void @free(ptr %retdrop.data203)
  store ptr null, ptr %retdrop.data.ptr200, align 8
  store i64 0, ptr %retdrop.len.ptr201, align 8
  store i64 0, ptr %retdrop.cap.ptr202, align 8
  br label %retdrop.done206

retdrop.done206:                                  ; preds = %retdrop.free205, %retdrop.done199
  %retdrop.data.ptr207 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 0
  %retdrop.len.ptr208 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 1
  %retdrop.cap.ptr209 = getelementptr inbounds { ptr, i64, i64 }, ptr %a, i32 0, i32 2
  %retdrop.data210 = load ptr, ptr %retdrop.data.ptr207, align 8
  %retdrop.isnull211 = icmp eq ptr %retdrop.data210, null
  br i1 %retdrop.isnull211, label %retdrop.done213, label %retdrop.free212

retdrop.free212:                                  ; preds = %retdrop.done206
  call void @free(ptr %retdrop.data210)
  store ptr null, ptr %retdrop.data.ptr207, align 8
  store i64 0, ptr %retdrop.len.ptr208, align 8
  store i64 0, ptr %retdrop.cap.ptr209, align 8
  br label %retdrop.done213

retdrop.done213:                                  ; preds = %retdrop.free212, %retdrop.done206
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

declare ptr @realloc(ptr, i64)

declare void @free(ptr)

declare i32 @printf(ptr, ...)

declare i64 @write(i32, ptr, i64)

declare void @abort()

attributes #0 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { noreturn }
