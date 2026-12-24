; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-gnu"

@gstr = private unnamed_addr constant [54 x i8] c"stobx runtime panic: integer multiplication overflow\0A\00"
@gstr.1 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.2 = private unnamed_addr constant [51 x i8] c"stobx runtime panic: integer subtraction overflow\0A\00"
@gstr.3 = private unnamed_addr constant [47 x i8] c"stobx runtime panic: null pointer dereference\0A\00"
@gstr.4 = private unnamed_addr constant [47 x i8] c"stobx runtime panic: list index out of bounds\0A\00"
@gstr.5 = private unnamed_addr constant [53 x i8] c"STOBX OVERDRIVE - Mega Boss Arena (Intent Ownership)\00"
@gstr.6 = private unnamed_addr constant [68 x i8] c"stobx runtime panic: division/remainder by zero or signed overflow\0A\00"
@gstr.7 = private unnamed_addr constant [2 x i8] c"+\00"
@gstr.8 = private unnamed_addr constant [2 x i8] c"S\00"
@gstr.9 = private unnamed_addr constant [2 x i8] c"3\00"
@gstr.10 = private unnamed_addr constant [2 x i8] c"E\00"
@gstr.11 = private unnamed_addr constant [10 x i8] c"MEGA BOSS\00"
@gstr.12 = private unnamed_addr constant [16 x i8] c"STOBX OVERDRIVE\00"
@gstr.13 = private unnamed_addr constant [3 x i8] c"HP\00"
@gstr.14 = private unnamed_addr constant [5 x i8] c"DASH\00"
@gstr.15 = private unnamed_addr constant [4 x i8] c"MEM\00"
@gstr.16 = private unnamed_addr constant [19 x i8] c"SHIFT:DASH P:PAUSE\00"
@gstr.17 = private unnamed_addr constant [56 x i8] c"INTENT OWNERSHIP: read / edit / own / auto / task / raw\00"
@gstr.18 = private unnamed_addr constant [54 x i8] c"WASD: MOVE   MOUSE: AIM/FIRE   SHIFT: DASH   P: PAUSE\00"
@gstr.19 = private unnamed_addr constant [31 x i8] c"PRESS ENTER OR CLICK TO LAUNCH\00"
@gstr.20 = private unnamed_addr constant [7 x i8] c"PAUSED\00"
@gstr.21 = private unnamed_addr constant [18 x i8] c"PRESS P TO RESUME\00"
@gstr.22 = private unnamed_addr constant [10 x i8] c"GAME OVER\00"
@gstr.23 = private unnamed_addr constant [28 x i8] c"PRESS R OR ENTER TO RESTART\00"

; Function Attrs: sspstrong
declare void @InitWindow(i32, i32, ptr) #0

; Function Attrs: sspstrong
declare void @SetTargetFPS(i32) #0

; Function Attrs: sspstrong
declare zeroext i1 @WindowShouldClose() #0

; Function Attrs: sspstrong
declare void @CloseWindow() #0

; Function Attrs: sspstrong
declare void @BeginDrawing() #0

; Function Attrs: sspstrong
declare void @EndDrawing() #0

; Function Attrs: sspstrong
declare void @ClearBackground(i32) #0

; Function Attrs: sspstrong
declare void @DrawRectangle(i32, i32, i32, i32, i32) #0

; Function Attrs: sspstrong
declare void @DrawRectangleLines(i32, i32, i32, i32, i32) #0

; Function Attrs: sspstrong
declare void @DrawCircle(i32, i32, float, i32) #0

; Function Attrs: sspstrong
declare void @DrawCircleLines(i32, i32, float, i32) #0

; Function Attrs: sspstrong
declare void @DrawLine(i32, i32, i32, i32, i32) #0

; Function Attrs: sspstrong
declare void @DrawText(ptr, i32, i32, i32, i32) #0

; Function Attrs: sspstrong
declare void @DrawFPS(i32, i32) #0

; Function Attrs: sspstrong
declare zeroext i1 @IsKeyDown(i32) #0

; Function Attrs: sspstrong
declare zeroext i1 @IsKeyPressed(i32) #0

; Function Attrs: sspstrong
declare zeroext i1 @IsMouseButtonDown(i32) #0

; Function Attrs: sspstrong
declare zeroext i1 @IsMouseButtonPressed(i32) #0

; Function Attrs: sspstrong
declare i32 @GetMouseX() #0

; Function Attrs: sspstrong
declare i32 @GetMouseY() #0

; Function Attrs: sspstrong
declare i32 @GetRandomValue(i32, i32) #0

; Function Attrs: sspstrong
define i32 @rgba(i32 %r, i32 %g, i32 %b, i32 %a) #0 {
entry:
  %a.addr = alloca i32, align 4
  %b.addr = alloca i32, align 4
  %g.addr = alloca i32, align 4
  %r.addr = alloca i32, align 4
  store i32 %r, ptr %r.addr, align 4
  store i32 %g, ptr %g.addr, align 4
  store i32 %b, ptr %b.addr, align 4
  store i32 %a, ptr %a.addr, align 4
  %loadtmp = load i32, ptr %r.addr, align 4
  %loadtmp1 = load i32, ptr %g.addr, align 4
  %mul.ov.res = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp1, i32 256)
  %mul.val = extractvalue { i32, i1 } %mul.ov.res, 0
  %mul.ov.flag = extractvalue { i32, i1 } %mul.ov.res, 1
  br i1 %mul.ov.flag, label %mul.ov.fail, label %mul.ov.ok

mul.ov.fail:                                      ; preds = %entry
  %0 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok:                                        ; preds = %entry
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp, i32 %mul.val)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %mul.ov.ok
  %1 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %mul.ov.ok
  %loadtmp2 = load i32, ptr %b.addr, align 4
  %mul.ov.res3 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp2, i32 65536)
  %mul.val4 = extractvalue { i32, i1 } %mul.ov.res3, 0
  %mul.ov.flag5 = extractvalue { i32, i1 } %mul.ov.res3, 1
  br i1 %mul.ov.flag5, label %mul.ov.fail6, label %mul.ov.ok7

mul.ov.fail6:                                     ; preds = %add.ov.ok
  %2 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok7:                                       ; preds = %add.ov.ok
  %add.ov.res8 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val, i32 %mul.val4)
  %add.val9 = extractvalue { i32, i1 } %add.ov.res8, 0
  %add.ov.flag10 = extractvalue { i32, i1 } %add.ov.res8, 1
  br i1 %add.ov.flag10, label %add.ov.fail11, label %add.ov.ok12

add.ov.fail11:                                    ; preds = %mul.ov.ok7
  %3 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok12:                                      ; preds = %mul.ov.ok7
  %loadtmp13 = load i32, ptr %a.addr, align 4
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 256, i32 %loadtmp13)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

sub.ov.fail:                                      ; preds = %add.ov.ok12
  %4 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %add.ov.ok12
  %mul.ov.res14 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %sub.val, i32 16777216)
  %mul.val15 = extractvalue { i32, i1 } %mul.ov.res14, 0
  %mul.ov.flag16 = extractvalue { i32, i1 } %mul.ov.res14, 1
  br i1 %mul.ov.flag16, label %mul.ov.fail17, label %mul.ov.ok18

mul.ov.fail17:                                    ; preds = %sub.ov.ok
  %5 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok18:                                      ; preds = %sub.ov.ok
  %sub.ov.res19 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %add.val9, i32 %mul.val15)
  %sub.val20 = extractvalue { i32, i1 } %sub.ov.res19, 0
  %sub.ov.flag21 = extractvalue { i32, i1 } %sub.ov.res19, 1
  br i1 %sub.ov.flag21, label %sub.ov.fail22, label %sub.ov.ok23

sub.ov.fail22:                                    ; preds = %mul.ov.ok18
  %6 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok23:                                      ; preds = %mul.ov.ok18
  ret i32 %sub.val20

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i32 @iabs(i32 %x) #0 {
entry:
  %x.addr = alloca i32, align 4
  store i32 %x, ptr %x.addr, align 4
  %loadtmp = load i32, ptr %x.addr, align 4
  %slt = icmp slt i32 %loadtmp, 0
  br i1 %slt, label %if.then, label %if.end

if.then:                                          ; preds = %entry
  %loadtmp1 = load i32, ptr %x.addr, align 4
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 0, i32 %loadtmp1)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

if.end:                                           ; preds = %ret.dead, %entry
  %loadtmp2 = load i32, ptr %x.addr, align 4
  ret i32 %loadtmp2

sub.ov.fail:                                      ; preds = %if.then
  %0 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %if.then
  ret i32 %sub.val

ret.dead:                                         ; No predecessors!
  br label %if.end

ret.dead3:                                        ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i32 @clamp_i(i32 %v, i32 %lo, i32 %hi) #0 {
entry:
  %hi.addr = alloca i32, align 4
  %lo.addr = alloca i32, align 4
  %v.addr = alloca i32, align 4
  store i32 %v, ptr %v.addr, align 4
  store i32 %lo, ptr %lo.addr, align 4
  store i32 %hi, ptr %hi.addr, align 4
  %loadtmp = load i32, ptr %v.addr, align 4
  %loadtmp1 = load i32, ptr %lo.addr, align 4
  %slt = icmp slt i32 %loadtmp, %loadtmp1
  br i1 %slt, label %if.then, label %if.end

if.then:                                          ; preds = %entry
  %loadtmp2 = load i32, ptr %lo.addr, align 4
  ret i32 %loadtmp2

if.end:                                           ; preds = %ret.dead, %entry
  %loadtmp3 = load i32, ptr %v.addr, align 4
  %loadtmp4 = load i32, ptr %hi.addr, align 4
  %sgt = icmp sgt i32 %loadtmp3, %loadtmp4
  br i1 %sgt, label %if.then5, label %if.end6

ret.dead:                                         ; No predecessors!
  br label %if.end

if.then5:                                         ; preds = %if.end
  %loadtmp7 = load i32, ptr %hi.addr, align 4
  ret i32 %loadtmp7

if.end6:                                          ; preds = %ret.dead8, %if.end
  %loadtmp9 = load i32, ptr %v.addr, align 4
  ret i32 %loadtmp9

ret.dead8:                                        ; No predecessors!
  br label %if.end6

ret.dead10:                                       ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define i1 @box_hit(i32 %ax, i32 %ay, i32 %aw, i32 %ah, i32 %bx, i32 %by, i32 %bw, i32 %bh) #0 {
entry:
  %bh.addr = alloca i32, align 4
  %bw.addr = alloca i32, align 4
  %by.addr = alloca i32, align 4
  %bx.addr = alloca i32, align 4
  %ah.addr = alloca i32, align 4
  %aw.addr = alloca i32, align 4
  %ay.addr = alloca i32, align 4
  %ax.addr = alloca i32, align 4
  store i32 %ax, ptr %ax.addr, align 4
  store i32 %ay, ptr %ay.addr, align 4
  store i32 %aw, ptr %aw.addr, align 4
  store i32 %ah, ptr %ah.addr, align 4
  store i32 %bx, ptr %bx.addr, align 4
  store i32 %by, ptr %by.addr, align 4
  store i32 %bw, ptr %bw.addr, align 4
  store i32 %bh, ptr %bh.addr, align 4
  %loadtmp = load i32, ptr %ax.addr, align 4
  %loadtmp1 = load i32, ptr %bx.addr, align 4
  %loadtmp2 = load i32, ptr %bw.addr, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1, i32 %loadtmp2)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %entry
  %0 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %entry
  %slt = icmp slt i32 %loadtmp, %add.val
  br i1 %slt, label %land.rhs, label %land.end

land.rhs:                                         ; preds = %add.ov.ok
  %loadtmp3 = load i32, ptr %ax.addr, align 4
  %loadtmp4 = load i32, ptr %aw.addr, align 4
  %add.ov.res5 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3, i32 %loadtmp4)
  %add.val6 = extractvalue { i32, i1 } %add.ov.res5, 0
  %add.ov.flag7 = extractvalue { i32, i1 } %add.ov.res5, 1
  br i1 %add.ov.flag7, label %add.ov.fail8, label %add.ov.ok9

land.end:                                         ; preds = %add.ov.ok9, %add.ov.ok
  %land.val = phi i1 [ false, %add.ov.ok ], [ %sgt, %add.ov.ok9 ]
  br i1 %land.val, label %land.rhs11, label %land.end12

add.ov.fail8:                                     ; preds = %land.rhs
  %1 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok9:                                       ; preds = %land.rhs
  %loadtmp10 = load i32, ptr %bx.addr, align 4
  %sgt = icmp sgt i32 %add.val6, %loadtmp10
  br label %land.end

land.rhs11:                                       ; preds = %land.end
  %loadtmp13 = load i32, ptr %ay.addr, align 4
  %loadtmp14 = load i32, ptr %by.addr, align 4
  %loadtmp15 = load i32, ptr %bh.addr, align 4
  %add.ov.res16 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp14, i32 %loadtmp15)
  %add.val17 = extractvalue { i32, i1 } %add.ov.res16, 0
  %add.ov.flag18 = extractvalue { i32, i1 } %add.ov.res16, 1
  br i1 %add.ov.flag18, label %add.ov.fail19, label %add.ov.ok20

land.end12:                                       ; preds = %add.ov.ok20, %land.end
  %land.val22 = phi i1 [ false, %land.end ], [ %slt21, %add.ov.ok20 ]
  br i1 %land.val22, label %land.rhs23, label %land.end24

add.ov.fail19:                                    ; preds = %land.rhs11
  %2 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok20:                                      ; preds = %land.rhs11
  %slt21 = icmp slt i32 %loadtmp13, %add.val17
  br label %land.end12

land.rhs23:                                       ; preds = %land.end12
  %loadtmp25 = load i32, ptr %ay.addr, align 4
  %loadtmp26 = load i32, ptr %ah.addr, align 4
  %add.ov.res27 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp25, i32 %loadtmp26)
  %add.val28 = extractvalue { i32, i1 } %add.ov.res27, 0
  %add.ov.flag29 = extractvalue { i32, i1 } %add.ov.res27, 1
  br i1 %add.ov.flag29, label %add.ov.fail30, label %add.ov.ok31

land.end24:                                       ; preds = %add.ov.ok31, %land.end12
  %land.val34 = phi i1 [ false, %land.end12 ], [ %sgt33, %add.ov.ok31 ]
  ret i1 %land.val34

add.ov.fail30:                                    ; preds = %land.rhs23
  %3 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok31:                                      ; preds = %land.rhs23
  %loadtmp32 = load i32, ptr %by.addr, align 4
  %sgt33 = icmp sgt i32 %add.val28, %loadtmp32
  br label %land.end24

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define void @init_pool(ptr %v, i32 %n, i32 %val) #0 {
entry:
  %i = alloca i32, align 4
  %val.addr = alloca i32, align 4
  %n.addr = alloca i32, align 4
  %v.addr = alloca ptr, align 8
  store ptr %v, ptr %v.addr, align 8
  store i32 %n, ptr %n.addr, align 4
  store i32 %val, ptr %val.addr, align 4
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok, %entry
  %loadtmp = load i32, ptr %i, align 4
  %loadtmp1 = load i32, ptr %n.addr, align 4
  %slt = icmp slt i32 %loadtmp, %loadtmp1
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %self.ptr.load = load ptr, ptr %v.addr, align 8
  %ptr.isnull = icmp eq ptr %self.ptr.load, null
  br i1 %ptr.isnull, label %ptr.null.fail, label %ptr.null.ok

while.exit:                                       ; preds = %while.cond
  ret void

ptr.null.fail:                                    ; preds = %while.body
  %0 = call i32 @_write(i32 2, ptr @gstr.3, i32 46)
  call void @abort() #3
  unreachable

ptr.null.ok:                                      ; preds = %while.body
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %self.ptr.load, i32 0, i32 2
  %loadtmp2 = load i32, ptr %val.addr, align 4
  %list.len = load i64, ptr %list.len.ptr, align 8
  %list.cap = load i64, ptr %list.cap.ptr, align 8
  %list.grow = icmp uge i64 %list.len, %list.cap
  br i1 %list.grow, label %list.grow.bb, label %list.after.grow

list.grow.bb:                                     ; preds = %ptr.null.ok
  %1 = icmp eq i64 %list.cap, 0
  %2 = mul i64 %list.cap, 2
  %list.newcap = select i1 %1, i64 4, i64 %2
  %list.bytes = mul i64 %list.newcap, 4
  %list.olddata = load ptr, ptr %list.data.ptr, align 8
  %list.newdata = call ptr @realloc(ptr %list.olddata, i64 %list.bytes)
  store ptr %list.newdata, ptr %list.data.ptr, align 8
  store i64 %list.newcap, ptr %list.cap.ptr, align 8
  br label %list.after.grow

list.after.grow:                                  ; preds = %list.grow.bb, %ptr.null.ok
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.push.ptr = getelementptr i32, ptr %list.data, i64 %list.len
  store i32 %loadtmp2, ptr %list.push.ptr, align 4
  %3 = add i64 %list.len, 1
  store i64 %3, ptr %list.len.ptr, align 8
  %loadtmp3 = load i32, ptr %i, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %list.after.grow
  %4 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %list.after.grow
  store i32 %add.val, ptr %i, align 4
  br label %while.cond
}

; Function Attrs: sspstrong
define i32 @count_gt0(ptr %v, i32 %n) #0 {
entry:
  %i = alloca i32, align 4
  %c = alloca i32, align 4
  %n.addr = alloca i32, align 4
  %v.addr = alloca ptr, align 8
  store ptr %v, ptr %v.addr, align 8
  store i32 %n, ptr %n.addr, align 4
  store i32 0, ptr %c, align 4
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok11, %entry
  %loadtmp = load i32, ptr %i, align 4
  %loadtmp1 = load i32, ptr %n.addr, align 4
  %slt = icmp slt i32 %loadtmp, %loadtmp1
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %loadtmp2 = load ptr, ptr %v.addr, align 8
  %loadtmp3 = load i32, ptr %i, align 4
  %sext = sext i32 %loadtmp3 to i64
  %list.idx.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp2, i32 0, i32 1
  %list.idx.len = load i64, ptr %list.idx.len.ptr, align 8
  %list.idx.neg = icmp slt i64 %sext, 0
  %list.idx.oob = icmp sge i64 %sext, %list.idx.len
  %list.idx.bad = or i1 %list.idx.neg, %list.idx.oob
  br i1 %list.idx.bad, label %list.idx.fail, label %list.idx.ok

while.exit:                                       ; preds = %while.cond
  %loadtmp12 = load i32, ptr %c, align 4
  ret i32 %loadtmp12

list.idx.fail:                                    ; preds = %while.body
  %0 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok:                                      ; preds = %while.body
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp2, i32 0, i32 0
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data, i64 %sext
  %loadtmp4 = load i32, ptr %list.elem.ptr, align 4
  %sgt = icmp sgt i32 %loadtmp4, 0
  br i1 %sgt, label %if.then, label %if.end

if.then:                                          ; preds = %list.idx.ok
  %loadtmp5 = load i32, ptr %c, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp5, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

if.end:                                           ; preds = %add.ov.ok, %list.idx.ok
  %loadtmp6 = load i32, ptr %i, align 4
  %add.ov.res7 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp6, i32 1)
  %add.val8 = extractvalue { i32, i1 } %add.ov.res7, 0
  %add.ov.flag9 = extractvalue { i32, i1 } %add.ov.res7, 1
  br i1 %add.ov.flag9, label %add.ov.fail10, label %add.ov.ok11

add.ov.fail:                                      ; preds = %if.then
  %1 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %if.then
  store i32 %add.val, ptr %c, align 4
  br label %if.end

add.ov.fail10:                                    ; preds = %if.end
  %2 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok11:                                      ; preds = %if.end
  store i32 %add.val8, ptr %i, align 4
  br label %while.cond

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: sspstrong
define void @spawn_fx(ptr %px, ptr %py, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %x, i32 %y, i32 %count, i32 %col, i32 %max_n) #0 {
entry:
  %i = alloca i32, align 4
  %done = alloca i32, align 4
  %max_n.addr = alloca i32, align 4
  %col.addr = alloca i32, align 4
  %count.addr = alloca i32, align 4
  %y.addr = alloca i32, align 4
  %x.addr = alloca i32, align 4
  %pcol.addr = alloca ptr, align 8
  %plife.addr = alloca ptr, align 8
  %pvy.addr = alloca ptr, align 8
  %pvx.addr = alloca ptr, align 8
  %py.addr = alloca ptr, align 8
  %px.addr = alloca ptr, align 8
  store ptr %px, ptr %px.addr, align 8
  store ptr %py, ptr %py.addr, align 8
  store ptr %pvx, ptr %pvx.addr, align 8
  store ptr %pvy, ptr %pvy.addr, align 8
  store ptr %plife, ptr %plife.addr, align 8
  store ptr %pcol, ptr %pcol.addr, align 8
  store i32 %x, ptr %x.addr, align 4
  store i32 %y, ptr %y.addr, align 4
  store i32 %count, ptr %count.addr, align 4
  store i32 %col, ptr %col.addr, align 4
  store i32 %max_n, ptr %max_n.addr, align 4
  store i32 0, ptr %done, align 4
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok90, %entry
  %loadtmp = load i32, ptr %i, align 4
  %loadtmp1 = load i32, ptr %max_n.addr, align 4
  %slt = icmp slt i32 %loadtmp, %loadtmp1
  br i1 %slt, label %land.rhs, label %land.end

while.body:                                       ; preds = %land.end
  %loadtmp5 = load ptr, ptr %plife.addr, align 8
  %loadtmp6 = load i32, ptr %i, align 4
  %sext = sext i32 %loadtmp6 to i64
  %list.idx.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp5, i32 0, i32 1
  %list.idx.len = load i64, ptr %list.idx.len.ptr, align 8
  %list.idx.neg = icmp slt i64 %sext, 0
  %list.idx.oob = icmp sge i64 %sext, %list.idx.len
  %list.idx.bad = or i1 %list.idx.neg, %list.idx.oob
  br i1 %list.idx.bad, label %list.idx.fail, label %list.idx.ok

while.exit:                                       ; preds = %land.end
  ret void

land.rhs:                                         ; preds = %while.cond
  %loadtmp2 = load i32, ptr %done, align 4
  %loadtmp3 = load i32, ptr %count.addr, align 4
  %slt4 = icmp slt i32 %loadtmp2, %loadtmp3
  br label %land.end

land.end:                                         ; preds = %land.rhs, %while.cond
  %land.val = phi i1 [ false, %while.cond ], [ %slt4, %land.rhs ]
  br i1 %land.val, label %while.body, label %while.exit

list.idx.fail:                                    ; preds = %while.body
  %0 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok:                                      ; preds = %while.body
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp5, i32 0, i32 0
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data, i64 %sext
  %loadtmp7 = load i32, ptr %list.elem.ptr, align 4
  %sle = icmp sle i32 %loadtmp7, 0
  br i1 %sle, label %if.then, label %if.end

if.then:                                          ; preds = %list.idx.ok
  %loadtmp8 = load ptr, ptr %px.addr, align 8
  %loadtmp9 = load i32, ptr %i, align 4
  %sext10 = sext i32 %loadtmp9 to i64
  %list.addr.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp8, i32 0, i32 1
  %list.addr.len = load i64, ptr %list.addr.len.ptr, align 8
  %list.addr.neg = icmp slt i64 %sext10, 0
  %list.addr.oob = icmp sge i64 %sext10, %list.addr.len
  %list.addr.bad = or i1 %list.addr.neg, %list.addr.oob
  br i1 %list.addr.bad, label %list.addr.fail, label %list.addr.ok

if.end:                                           ; preds = %add.ov.ok, %list.idx.ok
  %loadtmp85 = load i32, ptr %i, align 4
  %add.ov.res86 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp85, i32 1)
  %add.val87 = extractvalue { i32, i1 } %add.ov.res86, 0
  %add.ov.flag88 = extractvalue { i32, i1 } %add.ov.res86, 1
  br i1 %add.ov.flag88, label %add.ov.fail89, label %add.ov.ok90

list.addr.fail:                                   ; preds = %if.then
  %1 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok:                                     ; preds = %if.then
  %list.data.ptr11 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp8, i32 0, i32 0
  %list.data12 = load ptr, ptr %list.data.ptr11, align 8
  %list.elem.ptr13 = getelementptr i32, ptr %list.data12, i64 %sext10
  %loadtmp14 = load i32, ptr %x.addr, align 4
  store i32 %loadtmp14, ptr %list.elem.ptr13, align 4
  %loadtmp15 = load ptr, ptr %py.addr, align 8
  %loadtmp16 = load i32, ptr %i, align 4
  %sext17 = sext i32 %loadtmp16 to i64
  %list.addr.len.ptr18 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp15, i32 0, i32 1
  %list.addr.len19 = load i64, ptr %list.addr.len.ptr18, align 8
  %list.addr.neg20 = icmp slt i64 %sext17, 0
  %list.addr.oob21 = icmp sge i64 %sext17, %list.addr.len19
  %list.addr.bad22 = or i1 %list.addr.neg20, %list.addr.oob21
  br i1 %list.addr.bad22, label %list.addr.fail23, label %list.addr.ok24

list.addr.fail23:                                 ; preds = %list.addr.ok
  %2 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok24:                                   ; preds = %list.addr.ok
  %list.data.ptr25 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp15, i32 0, i32 0
  %list.data26 = load ptr, ptr %list.data.ptr25, align 8
  %list.elem.ptr27 = getelementptr i32, ptr %list.data26, i64 %sext17
  %loadtmp28 = load i32, ptr %y.addr, align 4
  store i32 %loadtmp28, ptr %list.elem.ptr27, align 4
  %loadtmp29 = load ptr, ptr %pvx.addr, align 8
  %loadtmp30 = load i32, ptr %i, align 4
  %sext31 = sext i32 %loadtmp30 to i64
  %list.addr.len.ptr32 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp29, i32 0, i32 1
  %list.addr.len33 = load i64, ptr %list.addr.len.ptr32, align 8
  %list.addr.neg34 = icmp slt i64 %sext31, 0
  %list.addr.oob35 = icmp sge i64 %sext31, %list.addr.len33
  %list.addr.bad36 = or i1 %list.addr.neg34, %list.addr.oob35
  br i1 %list.addr.bad36, label %list.addr.fail37, label %list.addr.ok38

list.addr.fail37:                                 ; preds = %list.addr.ok24
  %3 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok38:                                   ; preds = %list.addr.ok24
  %list.data.ptr39 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp29, i32 0, i32 0
  %list.data40 = load ptr, ptr %list.data.ptr39, align 8
  %list.elem.ptr41 = getelementptr i32, ptr %list.data40, i64 %sext31
  %calltmp = call i32 @GetRandomValue(i32 -7, i32 7)
  store i32 %calltmp, ptr %list.elem.ptr41, align 4
  %loadtmp42 = load ptr, ptr %pvy.addr, align 8
  %loadtmp43 = load i32, ptr %i, align 4
  %sext44 = sext i32 %loadtmp43 to i64
  %list.addr.len.ptr45 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp42, i32 0, i32 1
  %list.addr.len46 = load i64, ptr %list.addr.len.ptr45, align 8
  %list.addr.neg47 = icmp slt i64 %sext44, 0
  %list.addr.oob48 = icmp sge i64 %sext44, %list.addr.len46
  %list.addr.bad49 = or i1 %list.addr.neg47, %list.addr.oob48
  br i1 %list.addr.bad49, label %list.addr.fail50, label %list.addr.ok51

list.addr.fail50:                                 ; preds = %list.addr.ok38
  %4 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok51:                                   ; preds = %list.addr.ok38
  %list.data.ptr52 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp42, i32 0, i32 0
  %list.data53 = load ptr, ptr %list.data.ptr52, align 8
  %list.elem.ptr54 = getelementptr i32, ptr %list.data53, i64 %sext44
  %calltmp55 = call i32 @GetRandomValue(i32 -7, i32 7)
  store i32 %calltmp55, ptr %list.elem.ptr54, align 4
  %loadtmp56 = load ptr, ptr %plife.addr, align 8
  %loadtmp57 = load i32, ptr %i, align 4
  %sext58 = sext i32 %loadtmp57 to i64
  %list.addr.len.ptr59 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp56, i32 0, i32 1
  %list.addr.len60 = load i64, ptr %list.addr.len.ptr59, align 8
  %list.addr.neg61 = icmp slt i64 %sext58, 0
  %list.addr.oob62 = icmp sge i64 %sext58, %list.addr.len60
  %list.addr.bad63 = or i1 %list.addr.neg61, %list.addr.oob62
  br i1 %list.addr.bad63, label %list.addr.fail64, label %list.addr.ok65

list.addr.fail64:                                 ; preds = %list.addr.ok51
  %5 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok65:                                   ; preds = %list.addr.ok51
  %list.data.ptr66 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp56, i32 0, i32 0
  %list.data67 = load ptr, ptr %list.data.ptr66, align 8
  %list.elem.ptr68 = getelementptr i32, ptr %list.data67, i64 %sext58
  %calltmp69 = call i32 @GetRandomValue(i32 12, i32 34)
  store i32 %calltmp69, ptr %list.elem.ptr68, align 4
  %loadtmp70 = load ptr, ptr %pcol.addr, align 8
  %loadtmp71 = load i32, ptr %i, align 4
  %sext72 = sext i32 %loadtmp71 to i64
  %list.addr.len.ptr73 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp70, i32 0, i32 1
  %list.addr.len74 = load i64, ptr %list.addr.len.ptr73, align 8
  %list.addr.neg75 = icmp slt i64 %sext72, 0
  %list.addr.oob76 = icmp sge i64 %sext72, %list.addr.len74
  %list.addr.bad77 = or i1 %list.addr.neg75, %list.addr.oob76
  br i1 %list.addr.bad77, label %list.addr.fail78, label %list.addr.ok79

list.addr.fail78:                                 ; preds = %list.addr.ok65
  %6 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok79:                                   ; preds = %list.addr.ok65
  %list.data.ptr80 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp70, i32 0, i32 0
  %list.data81 = load ptr, ptr %list.data.ptr80, align 8
  %list.elem.ptr82 = getelementptr i32, ptr %list.data81, i64 %sext72
  %loadtmp83 = load i32, ptr %col.addr, align 4
  store i32 %loadtmp83, ptr %list.elem.ptr82, align 4
  %loadtmp84 = load i32, ptr %done, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp84, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %list.addr.ok79
  %7 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %list.addr.ok79
  store i32 %add.val, ptr %done, align 4
  br label %if.end

add.ov.fail89:                                    ; preds = %if.end
  %8 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok90:                                      ; preds = %if.end
  store i32 %add.val87, ptr %i, align 4
  br label %while.cond
}

; Function Attrs: sspstrong
define void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %x, i32 %y, i32 %vx, i32 %vy, i32 %team, i32 %max_n) #0 {
entry:
  %i = alloca i32, align 4
  %max_n.addr = alloca i32, align 4
  %team.addr = alloca i32, align 4
  %vy.addr = alloca i32, align 4
  %vx.addr = alloca i32, align 4
  %y.addr = alloca i32, align 4
  %x.addr = alloca i32, align 4
  %bteam.addr = alloca ptr, align 8
  %balive.addr = alloca ptr, align 8
  %bvy.addr = alloca ptr, align 8
  %bvx.addr = alloca ptr, align 8
  %by.addr = alloca ptr, align 8
  %bx.addr = alloca ptr, align 8
  store ptr %bx, ptr %bx.addr, align 8
  store ptr %by, ptr %by.addr, align 8
  store ptr %bvx, ptr %bvx.addr, align 8
  store ptr %bvy, ptr %bvy.addr, align 8
  store ptr %balive, ptr %balive.addr, align 8
  store ptr %bteam, ptr %bteam.addr, align 8
  store i32 %x, ptr %x.addr, align 4
  store i32 %y, ptr %y.addr, align 4
  store i32 %vx, ptr %vx.addr, align 4
  store i32 %vy, ptr %vy.addr, align 4
  store i32 %team, ptr %team.addr, align 4
  store i32 %max_n, ptr %max_n.addr, align 4
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok, %entry
  %loadtmp = load i32, ptr %i, align 4
  %loadtmp1 = load i32, ptr %max_n.addr, align 4
  %slt = icmp slt i32 %loadtmp, %loadtmp1
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %loadtmp2 = load ptr, ptr %balive.addr, align 8
  %loadtmp3 = load i32, ptr %i, align 4
  %sext = sext i32 %loadtmp3 to i64
  %list.idx.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp2, i32 0, i32 1
  %list.idx.len = load i64, ptr %list.idx.len.ptr, align 8
  %list.idx.neg = icmp slt i64 %sext, 0
  %list.idx.oob = icmp sge i64 %sext, %list.idx.len
  %list.idx.bad = or i1 %list.idx.neg, %list.idx.oob
  br i1 %list.idx.bad, label %list.idx.fail, label %list.idx.ok

while.exit:                                       ; preds = %while.cond
  ret void

list.idx.fail:                                    ; preds = %while.body
  %0 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok:                                      ; preds = %while.body
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp2, i32 0, i32 0
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data, i64 %sext
  %loadtmp4 = load i32, ptr %list.elem.ptr, align 4
  %eq = icmp eq i32 %loadtmp4, 0
  br i1 %eq, label %if.then, label %if.end

if.then:                                          ; preds = %list.idx.ok
  %loadtmp5 = load ptr, ptr %bx.addr, align 8
  %loadtmp6 = load i32, ptr %i, align 4
  %sext7 = sext i32 %loadtmp6 to i64
  %list.addr.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp5, i32 0, i32 1
  %list.addr.len = load i64, ptr %list.addr.len.ptr, align 8
  %list.addr.neg = icmp slt i64 %sext7, 0
  %list.addr.oob = icmp sge i64 %sext7, %list.addr.len
  %list.addr.bad = or i1 %list.addr.neg, %list.addr.oob
  br i1 %list.addr.bad, label %list.addr.fail, label %list.addr.ok

if.end:                                           ; preds = %ret.dead, %list.idx.ok
  %loadtmp81 = load i32, ptr %i, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp81, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

list.addr.fail:                                   ; preds = %if.then
  %1 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok:                                     ; preds = %if.then
  %list.data.ptr8 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp5, i32 0, i32 0
  %list.data9 = load ptr, ptr %list.data.ptr8, align 8
  %list.elem.ptr10 = getelementptr i32, ptr %list.data9, i64 %sext7
  %loadtmp11 = load i32, ptr %x.addr, align 4
  store i32 %loadtmp11, ptr %list.elem.ptr10, align 4
  %loadtmp12 = load ptr, ptr %by.addr, align 8
  %loadtmp13 = load i32, ptr %i, align 4
  %sext14 = sext i32 %loadtmp13 to i64
  %list.addr.len.ptr15 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp12, i32 0, i32 1
  %list.addr.len16 = load i64, ptr %list.addr.len.ptr15, align 8
  %list.addr.neg17 = icmp slt i64 %sext14, 0
  %list.addr.oob18 = icmp sge i64 %sext14, %list.addr.len16
  %list.addr.bad19 = or i1 %list.addr.neg17, %list.addr.oob18
  br i1 %list.addr.bad19, label %list.addr.fail20, label %list.addr.ok21

list.addr.fail20:                                 ; preds = %list.addr.ok
  %2 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok21:                                   ; preds = %list.addr.ok
  %list.data.ptr22 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp12, i32 0, i32 0
  %list.data23 = load ptr, ptr %list.data.ptr22, align 8
  %list.elem.ptr24 = getelementptr i32, ptr %list.data23, i64 %sext14
  %loadtmp25 = load i32, ptr %y.addr, align 4
  store i32 %loadtmp25, ptr %list.elem.ptr24, align 4
  %loadtmp26 = load ptr, ptr %bvx.addr, align 8
  %loadtmp27 = load i32, ptr %i, align 4
  %sext28 = sext i32 %loadtmp27 to i64
  %list.addr.len.ptr29 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp26, i32 0, i32 1
  %list.addr.len30 = load i64, ptr %list.addr.len.ptr29, align 8
  %list.addr.neg31 = icmp slt i64 %sext28, 0
  %list.addr.oob32 = icmp sge i64 %sext28, %list.addr.len30
  %list.addr.bad33 = or i1 %list.addr.neg31, %list.addr.oob32
  br i1 %list.addr.bad33, label %list.addr.fail34, label %list.addr.ok35

list.addr.fail34:                                 ; preds = %list.addr.ok21
  %3 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok35:                                   ; preds = %list.addr.ok21
  %list.data.ptr36 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp26, i32 0, i32 0
  %list.data37 = load ptr, ptr %list.data.ptr36, align 8
  %list.elem.ptr38 = getelementptr i32, ptr %list.data37, i64 %sext28
  %loadtmp39 = load i32, ptr %vx.addr, align 4
  store i32 %loadtmp39, ptr %list.elem.ptr38, align 4
  %loadtmp40 = load ptr, ptr %bvy.addr, align 8
  %loadtmp41 = load i32, ptr %i, align 4
  %sext42 = sext i32 %loadtmp41 to i64
  %list.addr.len.ptr43 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp40, i32 0, i32 1
  %list.addr.len44 = load i64, ptr %list.addr.len.ptr43, align 8
  %list.addr.neg45 = icmp slt i64 %sext42, 0
  %list.addr.oob46 = icmp sge i64 %sext42, %list.addr.len44
  %list.addr.bad47 = or i1 %list.addr.neg45, %list.addr.oob46
  br i1 %list.addr.bad47, label %list.addr.fail48, label %list.addr.ok49

list.addr.fail48:                                 ; preds = %list.addr.ok35
  %4 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok49:                                   ; preds = %list.addr.ok35
  %list.data.ptr50 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp40, i32 0, i32 0
  %list.data51 = load ptr, ptr %list.data.ptr50, align 8
  %list.elem.ptr52 = getelementptr i32, ptr %list.data51, i64 %sext42
  %loadtmp53 = load i32, ptr %vy.addr, align 4
  store i32 %loadtmp53, ptr %list.elem.ptr52, align 4
  %loadtmp54 = load ptr, ptr %balive.addr, align 8
  %loadtmp55 = load i32, ptr %i, align 4
  %sext56 = sext i32 %loadtmp55 to i64
  %list.addr.len.ptr57 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp54, i32 0, i32 1
  %list.addr.len58 = load i64, ptr %list.addr.len.ptr57, align 8
  %list.addr.neg59 = icmp slt i64 %sext56, 0
  %list.addr.oob60 = icmp sge i64 %sext56, %list.addr.len58
  %list.addr.bad61 = or i1 %list.addr.neg59, %list.addr.oob60
  br i1 %list.addr.bad61, label %list.addr.fail62, label %list.addr.ok63

list.addr.fail62:                                 ; preds = %list.addr.ok49
  %5 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok63:                                   ; preds = %list.addr.ok49
  %list.data.ptr64 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp54, i32 0, i32 0
  %list.data65 = load ptr, ptr %list.data.ptr64, align 8
  %list.elem.ptr66 = getelementptr i32, ptr %list.data65, i64 %sext56
  store i32 1, ptr %list.elem.ptr66, align 4
  %loadtmp67 = load ptr, ptr %bteam.addr, align 8
  %loadtmp68 = load i32, ptr %i, align 4
  %sext69 = sext i32 %loadtmp68 to i64
  %list.addr.len.ptr70 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp67, i32 0, i32 1
  %list.addr.len71 = load i64, ptr %list.addr.len.ptr70, align 8
  %list.addr.neg72 = icmp slt i64 %sext69, 0
  %list.addr.oob73 = icmp sge i64 %sext69, %list.addr.len71
  %list.addr.bad74 = or i1 %list.addr.neg72, %list.addr.oob73
  br i1 %list.addr.bad74, label %list.addr.fail75, label %list.addr.ok76

list.addr.fail75:                                 ; preds = %list.addr.ok63
  %6 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok76:                                   ; preds = %list.addr.ok63
  %list.data.ptr77 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp67, i32 0, i32 0
  %list.data78 = load ptr, ptr %list.data.ptr77, align 8
  %list.elem.ptr79 = getelementptr i32, ptr %list.data78, i64 %sext69
  %loadtmp80 = load i32, ptr %team.addr, align 4
  store i32 %loadtmp80, ptr %list.elem.ptr79, align 4
  ret void

ret.dead:                                         ; No predecessors!
  br label %if.end

add.ov.fail:                                      ; preds = %if.end
  %7 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %if.end
  store i32 %add.val, ptr %i, align 4
  br label %while.cond
}

; Function Attrs: sspstrong
define void @spawn_enemy(ptr %ex, ptr %ey, ptr %ehp, ptr %emaxhp, ptr %ecd, ptr %etype, i32 %W, i32 %H, i32 %wave, i32 %max_n) #0 {
entry:
  %hp = alloca i32, align 4
  %t = alloca i32, align 4
  %side = alloca i32, align 4
  %i = alloca i32, align 4
  %max_n.addr = alloca i32, align 4
  %wave.addr = alloca i32, align 4
  %H.addr = alloca i32, align 4
  %W.addr = alloca i32, align 4
  %etype.addr = alloca ptr, align 8
  %ecd.addr = alloca ptr, align 8
  %emaxhp.addr = alloca ptr, align 8
  %ehp.addr = alloca ptr, align 8
  %ey.addr = alloca ptr, align 8
  %ex.addr = alloca ptr, align 8
  store ptr %ex, ptr %ex.addr, align 8
  store ptr %ey, ptr %ey.addr, align 8
  store ptr %ehp, ptr %ehp.addr, align 8
  store ptr %emaxhp, ptr %emaxhp.addr, align 8
  store ptr %ecd, ptr %ecd.addr, align 8
  store ptr %etype, ptr %etype.addr, align 8
  store i32 %W, ptr %W.addr, align 4
  store i32 %H, ptr %H.addr, align 4
  store i32 %wave, ptr %wave.addr, align 4
  store i32 %max_n, ptr %max_n.addr, align 4
  store i32 0, ptr %i, align 4
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok219, %entry
  %loadtmp = load i32, ptr %i, align 4
  %loadtmp1 = load i32, ptr %max_n.addr, align 4
  %slt = icmp slt i32 %loadtmp, %loadtmp1
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %loadtmp2 = load ptr, ptr %ehp.addr, align 8
  %loadtmp3 = load i32, ptr %i, align 4
  %sext = sext i32 %loadtmp3 to i64
  %list.idx.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp2, i32 0, i32 1
  %list.idx.len = load i64, ptr %list.idx.len.ptr, align 8
  %list.idx.neg = icmp slt i64 %sext, 0
  %list.idx.oob = icmp sge i64 %sext, %list.idx.len
  %list.idx.bad = or i1 %list.idx.neg, %list.idx.oob
  br i1 %list.idx.bad, label %list.idx.fail, label %list.idx.ok

while.exit:                                       ; preds = %while.cond
  ret void

list.idx.fail:                                    ; preds = %while.body
  %0 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok:                                      ; preds = %while.body
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp2, i32 0, i32 0
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data, i64 %sext
  %loadtmp4 = load i32, ptr %list.elem.ptr, align 4
  %sle = icmp sle i32 %loadtmp4, 0
  br i1 %sle, label %if.then, label %if.end

if.then:                                          ; preds = %list.idx.ok
  %calltmp = call i32 @GetRandomValue(i32 0, i32 3)
  store i32 %calltmp, ptr %side, align 4
  %loadtmp5 = load i32, ptr %side, align 4
  %eq = icmp eq i32 %loadtmp5, 0
  br i1 %eq, label %if.then6, label %if.else

if.end:                                           ; preds = %ret.dead, %list.idx.ok
  %loadtmp214 = load i32, ptr %i, align 4
  %add.ov.res215 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp214, i32 1)
  %add.val216 = extractvalue { i32, i1 } %add.ov.res215, 0
  %add.ov.flag217 = extractvalue { i32, i1 } %add.ov.res215, 1
  br i1 %add.ov.flag217, label %add.ov.fail218, label %add.ov.ok219

if.then6:                                         ; preds = %if.then
  %loadtmp8 = load ptr, ptr %ex.addr, align 8
  %loadtmp9 = load i32, ptr %i, align 4
  %sext10 = sext i32 %loadtmp9 to i64
  %list.addr.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp8, i32 0, i32 1
  %list.addr.len = load i64, ptr %list.addr.len.ptr, align 8
  %list.addr.neg = icmp slt i64 %sext10, 0
  %list.addr.oob = icmp sge i64 %sext10, %list.addr.len
  %list.addr.bad = or i1 %list.addr.neg, %list.addr.oob
  br i1 %list.addr.bad, label %list.addr.fail, label %list.addr.ok

if.else:                                          ; preds = %if.then
  %loadtmp29 = load i32, ptr %side, align 4
  %eq30 = icmp eq i32 %loadtmp29, 1
  br i1 %eq30, label %if.then31, label %if.else32

if.end7:                                          ; preds = %if.end33, %list.addr.ok25
  %calltmp150 = call i32 @GetRandomValue(i32 0, i32 2)
  store i32 %calltmp150, ptr %t, align 4
  %loadtmp151 = load ptr, ptr %etype.addr, align 8
  %loadtmp152 = load i32, ptr %i, align 4
  %sext153 = sext i32 %loadtmp152 to i64
  %list.addr.len.ptr154 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp151, i32 0, i32 1
  %list.addr.len155 = load i64, ptr %list.addr.len.ptr154, align 8
  %list.addr.neg156 = icmp slt i64 %sext153, 0
  %list.addr.oob157 = icmp sge i64 %sext153, %list.addr.len155
  %list.addr.bad158 = or i1 %list.addr.neg156, %list.addr.oob157
  br i1 %list.addr.bad158, label %list.addr.fail159, label %list.addr.ok160

list.addr.fail:                                   ; preds = %if.then6
  %1 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok:                                     ; preds = %if.then6
  %list.data.ptr11 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp8, i32 0, i32 0
  %list.data12 = load ptr, ptr %list.data.ptr11, align 8
  %list.elem.ptr13 = getelementptr i32, ptr %list.data12, i64 %sext10
  %loadtmp14 = load i32, ptr %W.addr, align 4
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp14, i32 70)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

sub.ov.fail:                                      ; preds = %list.addr.ok
  %2 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %list.addr.ok
  %calltmp15 = call i32 @GetRandomValue(i32 40, i32 %sub.val)
  store i32 %calltmp15, ptr %list.elem.ptr13, align 4
  %loadtmp16 = load ptr, ptr %ey.addr, align 8
  %loadtmp17 = load i32, ptr %i, align 4
  %sext18 = sext i32 %loadtmp17 to i64
  %list.addr.len.ptr19 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp16, i32 0, i32 1
  %list.addr.len20 = load i64, ptr %list.addr.len.ptr19, align 8
  %list.addr.neg21 = icmp slt i64 %sext18, 0
  %list.addr.oob22 = icmp sge i64 %sext18, %list.addr.len20
  %list.addr.bad23 = or i1 %list.addr.neg21, %list.addr.oob22
  br i1 %list.addr.bad23, label %list.addr.fail24, label %list.addr.ok25

list.addr.fail24:                                 ; preds = %sub.ov.ok
  %3 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok25:                                   ; preds = %sub.ov.ok
  %list.data.ptr26 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp16, i32 0, i32 0
  %list.data27 = load ptr, ptr %list.data.ptr26, align 8
  %list.elem.ptr28 = getelementptr i32, ptr %list.data27, i64 %sext18
  store i32 72, ptr %list.elem.ptr28, align 4
  br label %if.end7

if.then31:                                        ; preds = %if.else
  %loadtmp34 = load ptr, ptr %ex.addr, align 8
  %loadtmp35 = load i32, ptr %i, align 4
  %sext36 = sext i32 %loadtmp35 to i64
  %list.addr.len.ptr37 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp34, i32 0, i32 1
  %list.addr.len38 = load i64, ptr %list.addr.len.ptr37, align 8
  %list.addr.neg39 = icmp slt i64 %sext36, 0
  %list.addr.oob40 = icmp sge i64 %sext36, %list.addr.len38
  %list.addr.bad41 = or i1 %list.addr.neg39, %list.addr.oob40
  br i1 %list.addr.bad41, label %list.addr.fail42, label %list.addr.ok43

if.else32:                                        ; preds = %if.else
  %loadtmp73 = load i32, ptr %side, align 4
  %eq74 = icmp eq i32 %loadtmp73, 2
  br i1 %eq74, label %if.then75, label %if.else76

if.end33:                                         ; preds = %if.end77, %sub.ov.ok72
  br label %if.end7

list.addr.fail42:                                 ; preds = %if.then31
  %4 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok43:                                   ; preds = %if.then31
  %list.data.ptr44 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp34, i32 0, i32 0
  %list.data45 = load ptr, ptr %list.data.ptr44, align 8
  %list.elem.ptr46 = getelementptr i32, ptr %list.data45, i64 %sext36
  %loadtmp47 = load i32, ptr %W.addr, align 4
  %sub.ov.res48 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp47, i32 70)
  %sub.val49 = extractvalue { i32, i1 } %sub.ov.res48, 0
  %sub.ov.flag50 = extractvalue { i32, i1 } %sub.ov.res48, 1
  br i1 %sub.ov.flag50, label %sub.ov.fail51, label %sub.ov.ok52

sub.ov.fail51:                                    ; preds = %list.addr.ok43
  %5 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok52:                                      ; preds = %list.addr.ok43
  %calltmp53 = call i32 @GetRandomValue(i32 40, i32 %sub.val49)
  store i32 %calltmp53, ptr %list.elem.ptr46, align 4
  %loadtmp54 = load ptr, ptr %ey.addr, align 8
  %loadtmp55 = load i32, ptr %i, align 4
  %sext56 = sext i32 %loadtmp55 to i64
  %list.addr.len.ptr57 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp54, i32 0, i32 1
  %list.addr.len58 = load i64, ptr %list.addr.len.ptr57, align 8
  %list.addr.neg59 = icmp slt i64 %sext56, 0
  %list.addr.oob60 = icmp sge i64 %sext56, %list.addr.len58
  %list.addr.bad61 = or i1 %list.addr.neg59, %list.addr.oob60
  br i1 %list.addr.bad61, label %list.addr.fail62, label %list.addr.ok63

list.addr.fail62:                                 ; preds = %sub.ov.ok52
  %6 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok63:                                   ; preds = %sub.ov.ok52
  %list.data.ptr64 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp54, i32 0, i32 0
  %list.data65 = load ptr, ptr %list.data.ptr64, align 8
  %list.elem.ptr66 = getelementptr i32, ptr %list.data65, i64 %sext56
  %loadtmp67 = load i32, ptr %H.addr, align 4
  %sub.ov.res68 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp67, i32 70)
  %sub.val69 = extractvalue { i32, i1 } %sub.ov.res68, 0
  %sub.ov.flag70 = extractvalue { i32, i1 } %sub.ov.res68, 1
  br i1 %sub.ov.flag70, label %sub.ov.fail71, label %sub.ov.ok72

sub.ov.fail71:                                    ; preds = %list.addr.ok63
  %7 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok72:                                      ; preds = %list.addr.ok63
  store i32 %sub.val69, ptr %list.elem.ptr66, align 4
  br label %if.end33

if.then75:                                        ; preds = %if.else32
  %loadtmp78 = load ptr, ptr %ex.addr, align 8
  %loadtmp79 = load i32, ptr %i, align 4
  %sext80 = sext i32 %loadtmp79 to i64
  %list.addr.len.ptr81 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp78, i32 0, i32 1
  %list.addr.len82 = load i64, ptr %list.addr.len.ptr81, align 8
  %list.addr.neg83 = icmp slt i64 %sext80, 0
  %list.addr.oob84 = icmp sge i64 %sext80, %list.addr.len82
  %list.addr.bad85 = or i1 %list.addr.neg83, %list.addr.oob84
  br i1 %list.addr.bad85, label %list.addr.fail86, label %list.addr.ok87

if.else76:                                        ; preds = %if.else32
  %loadtmp111 = load ptr, ptr %ex.addr, align 8
  %loadtmp112 = load i32, ptr %i, align 4
  %sext113 = sext i32 %loadtmp112 to i64
  %list.addr.len.ptr114 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp111, i32 0, i32 1
  %list.addr.len115 = load i64, ptr %list.addr.len.ptr114, align 8
  %list.addr.neg116 = icmp slt i64 %sext113, 0
  %list.addr.oob117 = icmp sge i64 %sext113, %list.addr.len115
  %list.addr.bad118 = or i1 %list.addr.neg116, %list.addr.oob117
  br i1 %list.addr.bad118, label %list.addr.fail119, label %list.addr.ok120

if.end77:                                         ; preds = %sub.ov.ok148, %sub.ov.ok109
  br label %if.end33

list.addr.fail86:                                 ; preds = %if.then75
  %8 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok87:                                   ; preds = %if.then75
  %list.data.ptr88 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp78, i32 0, i32 0
  %list.data89 = load ptr, ptr %list.data.ptr88, align 8
  %list.elem.ptr90 = getelementptr i32, ptr %list.data89, i64 %sext80
  store i32 24, ptr %list.elem.ptr90, align 4
  %loadtmp91 = load ptr, ptr %ey.addr, align 8
  %loadtmp92 = load i32, ptr %i, align 4
  %sext93 = sext i32 %loadtmp92 to i64
  %list.addr.len.ptr94 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp91, i32 0, i32 1
  %list.addr.len95 = load i64, ptr %list.addr.len.ptr94, align 8
  %list.addr.neg96 = icmp slt i64 %sext93, 0
  %list.addr.oob97 = icmp sge i64 %sext93, %list.addr.len95
  %list.addr.bad98 = or i1 %list.addr.neg96, %list.addr.oob97
  br i1 %list.addr.bad98, label %list.addr.fail99, label %list.addr.ok100

list.addr.fail99:                                 ; preds = %list.addr.ok87
  %9 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok100:                                  ; preds = %list.addr.ok87
  %list.data.ptr101 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp91, i32 0, i32 0
  %list.data102 = load ptr, ptr %list.data.ptr101, align 8
  %list.elem.ptr103 = getelementptr i32, ptr %list.data102, i64 %sext93
  %loadtmp104 = load i32, ptr %H.addr, align 4
  %sub.ov.res105 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp104, i32 80)
  %sub.val106 = extractvalue { i32, i1 } %sub.ov.res105, 0
  %sub.ov.flag107 = extractvalue { i32, i1 } %sub.ov.res105, 1
  br i1 %sub.ov.flag107, label %sub.ov.fail108, label %sub.ov.ok109

sub.ov.fail108:                                   ; preds = %list.addr.ok100
  %10 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok109:                                     ; preds = %list.addr.ok100
  %calltmp110 = call i32 @GetRandomValue(i32 80, i32 %sub.val106)
  store i32 %calltmp110, ptr %list.elem.ptr103, align 4
  br label %if.end77

list.addr.fail119:                                ; preds = %if.else76
  %11 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok120:                                  ; preds = %if.else76
  %list.data.ptr121 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp111, i32 0, i32 0
  %list.data122 = load ptr, ptr %list.data.ptr121, align 8
  %list.elem.ptr123 = getelementptr i32, ptr %list.data122, i64 %sext113
  %loadtmp124 = load i32, ptr %W.addr, align 4
  %sub.ov.res125 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp124, i32 64)
  %sub.val126 = extractvalue { i32, i1 } %sub.ov.res125, 0
  %sub.ov.flag127 = extractvalue { i32, i1 } %sub.ov.res125, 1
  br i1 %sub.ov.flag127, label %sub.ov.fail128, label %sub.ov.ok129

sub.ov.fail128:                                   ; preds = %list.addr.ok120
  %12 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok129:                                     ; preds = %list.addr.ok120
  store i32 %sub.val126, ptr %list.elem.ptr123, align 4
  %loadtmp130 = load ptr, ptr %ey.addr, align 8
  %loadtmp131 = load i32, ptr %i, align 4
  %sext132 = sext i32 %loadtmp131 to i64
  %list.addr.len.ptr133 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp130, i32 0, i32 1
  %list.addr.len134 = load i64, ptr %list.addr.len.ptr133, align 8
  %list.addr.neg135 = icmp slt i64 %sext132, 0
  %list.addr.oob136 = icmp sge i64 %sext132, %list.addr.len134
  %list.addr.bad137 = or i1 %list.addr.neg135, %list.addr.oob136
  br i1 %list.addr.bad137, label %list.addr.fail138, label %list.addr.ok139

list.addr.fail138:                                ; preds = %sub.ov.ok129
  %13 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok139:                                  ; preds = %sub.ov.ok129
  %list.data.ptr140 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp130, i32 0, i32 0
  %list.data141 = load ptr, ptr %list.data.ptr140, align 8
  %list.elem.ptr142 = getelementptr i32, ptr %list.data141, i64 %sext132
  %loadtmp143 = load i32, ptr %H.addr, align 4
  %sub.ov.res144 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp143, i32 80)
  %sub.val145 = extractvalue { i32, i1 } %sub.ov.res144, 0
  %sub.ov.flag146 = extractvalue { i32, i1 } %sub.ov.res144, 1
  br i1 %sub.ov.flag146, label %sub.ov.fail147, label %sub.ov.ok148

sub.ov.fail147:                                   ; preds = %list.addr.ok139
  %14 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok148:                                     ; preds = %list.addr.ok139
  %calltmp149 = call i32 @GetRandomValue(i32 80, i32 %sub.val145)
  store i32 %calltmp149, ptr %list.elem.ptr142, align 4
  br label %if.end77

list.addr.fail159:                                ; preds = %if.end7
  %15 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok160:                                  ; preds = %if.end7
  %list.data.ptr161 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp151, i32 0, i32 0
  %list.data162 = load ptr, ptr %list.data.ptr161, align 8
  %list.elem.ptr163 = getelementptr i32, ptr %list.data162, i64 %sext153
  %loadtmp164 = load i32, ptr %t, align 4
  store i32 %loadtmp164, ptr %list.elem.ptr163, align 4
  %loadtmp165 = load i32, ptr %wave.addr, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 2, i32 %loadtmp165)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %list.addr.ok160
  %16 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %list.addr.ok160
  %loadtmp166 = load i32, ptr %t, align 4
  %mul.ov.res = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp166, i32 2)
  %mul.val = extractvalue { i32, i1 } %mul.ov.res, 0
  %mul.ov.flag = extractvalue { i32, i1 } %mul.ov.res, 1
  br i1 %mul.ov.flag, label %mul.ov.fail, label %mul.ov.ok

mul.ov.fail:                                      ; preds = %add.ov.ok
  %17 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok:                                        ; preds = %add.ov.ok
  %add.ov.res167 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val, i32 %mul.val)
  %add.val168 = extractvalue { i32, i1 } %add.ov.res167, 0
  %add.ov.flag169 = extractvalue { i32, i1 } %add.ov.res167, 1
  br i1 %add.ov.flag169, label %add.ov.fail170, label %add.ov.ok171

add.ov.fail170:                                   ; preds = %mul.ov.ok
  %18 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok171:                                     ; preds = %mul.ov.ok
  store i32 %add.val168, ptr %hp, align 4
  %loadtmp172 = load ptr, ptr %ehp.addr, align 8
  %loadtmp173 = load i32, ptr %i, align 4
  %sext174 = sext i32 %loadtmp173 to i64
  %list.addr.len.ptr175 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp172, i32 0, i32 1
  %list.addr.len176 = load i64, ptr %list.addr.len.ptr175, align 8
  %list.addr.neg177 = icmp slt i64 %sext174, 0
  %list.addr.oob178 = icmp sge i64 %sext174, %list.addr.len176
  %list.addr.bad179 = or i1 %list.addr.neg177, %list.addr.oob178
  br i1 %list.addr.bad179, label %list.addr.fail180, label %list.addr.ok181

list.addr.fail180:                                ; preds = %add.ov.ok171
  %19 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok181:                                  ; preds = %add.ov.ok171
  %list.data.ptr182 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp172, i32 0, i32 0
  %list.data183 = load ptr, ptr %list.data.ptr182, align 8
  %list.elem.ptr184 = getelementptr i32, ptr %list.data183, i64 %sext174
  %loadtmp185 = load i32, ptr %hp, align 4
  store i32 %loadtmp185, ptr %list.elem.ptr184, align 4
  %loadtmp186 = load ptr, ptr %emaxhp.addr, align 8
  %loadtmp187 = load i32, ptr %i, align 4
  %sext188 = sext i32 %loadtmp187 to i64
  %list.addr.len.ptr189 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp186, i32 0, i32 1
  %list.addr.len190 = load i64, ptr %list.addr.len.ptr189, align 8
  %list.addr.neg191 = icmp slt i64 %sext188, 0
  %list.addr.oob192 = icmp sge i64 %sext188, %list.addr.len190
  %list.addr.bad193 = or i1 %list.addr.neg191, %list.addr.oob192
  br i1 %list.addr.bad193, label %list.addr.fail194, label %list.addr.ok195

list.addr.fail194:                                ; preds = %list.addr.ok181
  %20 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok195:                                  ; preds = %list.addr.ok181
  %list.data.ptr196 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp186, i32 0, i32 0
  %list.data197 = load ptr, ptr %list.data.ptr196, align 8
  %list.elem.ptr198 = getelementptr i32, ptr %list.data197, i64 %sext188
  %loadtmp199 = load i32, ptr %hp, align 4
  store i32 %loadtmp199, ptr %list.elem.ptr198, align 4
  %loadtmp200 = load ptr, ptr %ecd.addr, align 8
  %loadtmp201 = load i32, ptr %i, align 4
  %sext202 = sext i32 %loadtmp201 to i64
  %list.addr.len.ptr203 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp200, i32 0, i32 1
  %list.addr.len204 = load i64, ptr %list.addr.len.ptr203, align 8
  %list.addr.neg205 = icmp slt i64 %sext202, 0
  %list.addr.oob206 = icmp sge i64 %sext202, %list.addr.len204
  %list.addr.bad207 = or i1 %list.addr.neg205, %list.addr.oob206
  br i1 %list.addr.bad207, label %list.addr.fail208, label %list.addr.ok209

list.addr.fail208:                                ; preds = %list.addr.ok195
  %21 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok209:                                  ; preds = %list.addr.ok195
  %list.data.ptr210 = getelementptr inbounds { ptr, i64, i64 }, ptr %loadtmp200, i32 0, i32 0
  %list.data211 = load ptr, ptr %list.data.ptr210, align 8
  %list.elem.ptr212 = getelementptr i32, ptr %list.data211, i64 %sext202
  %calltmp213 = call i32 @GetRandomValue(i32 30, i32 85)
  store i32 %calltmp213, ptr %list.elem.ptr212, align 4
  ret void

ret.dead:                                         ; No predecessors!
  br label %if.end

add.ov.fail218:                                   ; preds = %if.end
  %22 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok219:                                     ; preds = %if.end
  store i32 %add.val216, ptr %i, align 4
  br label %while.cond
}

define i32 @main() #1 {
entry:
  %total_act = alloca i32, align 4
  %list.tmp3659 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3638 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3617 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3599 = alloca { ptr, i64, i64 }, align 8
  %dp = alloca i32, align 4
  %list.tmp3565 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3544 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3522 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3501 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3482 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3464 = alloca { ptr, i64, i64 }, align 8
  %db = alloca i32, align 4
  %list.tmp3278 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3258 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3232 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3211 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3184 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3163 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3136 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3110 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3088 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3067 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3045 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3024 = alloca { ptr, i64, i64 }, align 8
  %list.tmp3005 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2983 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2962 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2943 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2925 = alloca { ptr, i64, i64 }, align 8
  %de = alloca i32, align 4
  %gx = alloca i32, align 4
  %list.tmp2521 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2506 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2485 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2464 = alloca { ptr, i64, i64 }, align 8
  %sy = alloca i32, align 4
  %sx = alloca i32, align 4
  %list.tmp2374 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp2360 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2340 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2325 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp2311 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2291 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2276 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp2262 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2244 = alloca { ptr, i64, i64 }, align 8
  %pi = alloca i32, align 4
  %list.addr.tmp2214 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2195 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2177 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp2086 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2061 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2041 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2022 = alloca { ptr, i64, i64 }, align 8
  %list.tmp2004 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1977 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1957 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1926 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1906 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1884 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1864 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1840 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1823 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1808 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1788 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1774 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1760 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1741 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1726 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1706 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1686 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1668 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1646 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1576 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1561 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1541 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1515 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1495 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1471 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1453 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1439 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1414 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1395 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1370 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1352 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1332 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1317 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1303 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1283 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1268 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1254 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1236 = alloca { ptr, i64, i64 }, align 8
  %bi = alloca i32, align 4
  %list.tmp1195 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1180 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1152 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1096 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1076 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1062 = alloca { ptr, i64, i64 }, align 8
  %list.tmp1019 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp1005 = alloca { ptr, i64, i64 }, align 8
  %list.tmp962 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp948 = alloca { ptr, i64, i64 }, align 8
  %list.tmp918 = alloca { ptr, i64, i64 }, align 8
  %espd = alloca i32, align 4
  %d = alloca i32, align 4
  %dy = alloca i32, align 4
  %dx = alloca i32, align 4
  %list.tmp875 = alloca { ptr, i64, i64 }, align 8
  %ecy = alloca i32, align 4
  %list.tmp855 = alloca { ptr, i64, i64 }, align 8
  %ecx = alloca i32, align 4
  %list.tmp837 = alloca { ptr, i64, i64 }, align 8
  %ei = alloca i32, align 4
  %bcy = alloca i32, align 4
  %bcx = alloca i32, align 4
  %md = alloca i32, align 4
  %mdy = alloca i32, align 4
  %mdx = alloca i32, align 4
  %pcy = alloca i32, align 4
  %pcx = alloca i32, align 4
  %my = alloca i32, align 4
  %mx = alloca i32, align 4
  %spd = alloca i32, align 4
  %list.addr.tmp277 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp251 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp225 = alloca { ptr, i64, i64 }, align 8
  %k = alloca i32, align 4
  %list.addr.tmp166 = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp152 = alloca { ptr, i64, i64 }, align 8
  %list.tmp136 = alloca { ptr, i64, i64 }, align 8
  %list.tmp116 = alloca { ptr, i64, i64 }, align 8
  %list.tmp = alloca { ptr, i64, i64 }, align 8
  %list.addr.tmp = alloca { ptr, i64, i64 }, align 8
  %pu_k = alloca i32, align 4
  %pu_y = alloca i32, align 4
  %pu_x = alloca i32, align 4
  %pu_on = alloca i32, align 4
  %next_boss_wave = alloca i32, align 4
  %boss_cd = alloca i32, align 4
  %boss_dir = alloca i32, align 4
  %boss_y = alloca i32, align 4
  %boss_x = alloca i32, align 4
  %boss_max = alloca i32, align 4
  %boss_hp = alloca i32, align 4
  %aim_dy = alloca i32, align 4
  %aim_dx = alloca i32, align 4
  %flash = alloca i32, align 4
  %shake = alloca i32, align 4
  %spawn_t = alloca i32, align 4
  %wave = alloca i32, align 4
  %kills = alloca i32, align 4
  %reload = alloca i32, align 4
  %dash_cd = alloca i32, align 4
  %triple = alloca i32, align 4
  %shield = alloca i32, align 4
  %php = alloca i32, align 4
  %py = alloca i32, align 4
  %px = alloca i32, align 4
  %state = alloca i32, align 4
  %si = alloca i32, align 4
  %ss_l = alloca { ptr, i64, i64 }, align 8
  %sy_l = alloca { ptr, i64, i64 }, align 8
  %sx_l = alloca { ptr, i64, i64 }, align 8
  %pcol = alloca { ptr, i64, i64 }, align 8
  %plife = alloca { ptr, i64, i64 }, align 8
  %pvy = alloca { ptr, i64, i64 }, align 8
  %pvx = alloca { ptr, i64, i64 }, align 8
  %ppy = alloca { ptr, i64, i64 }, align 8
  %ppx = alloca { ptr, i64, i64 }, align 8
  %etype = alloca { ptr, i64, i64 }, align 8
  %ecd = alloca { ptr, i64, i64 }, align 8
  %emaxhp = alloca { ptr, i64, i64 }, align 8
  %ehp = alloca { ptr, i64, i64 }, align 8
  %ey = alloca { ptr, i64, i64 }, align 8
  %ex = alloca { ptr, i64, i64 }, align 8
  %bteam = alloca { ptr, i64, i64 }, align 8
  %balive = alloca { ptr, i64, i64 }, align 8
  %bvy = alloca { ptr, i64, i64 }, align 8
  %bvx = alloca { ptr, i64, i64 }, align 8
  %by = alloca { ptr, i64, i64 }, align 8
  %bx = alloca { ptr, i64, i64 }, align 8
  %c_dim = alloca i32, align 4
  %c_white = alloca i32, align 4
  %c_grn = alloca i32, align 4
  %c_pur = alloca i32, align 4
  %c_org = alloca i32, align 4
  %c_red = alloca i32, align 4
  %c_gold = alloca i32, align 4
  %c_cyan = alloca i32, align 4
  %c_hud = alloca i32, align 4
  %c_grid = alloca i32, align 4
  %c_bg = alloca i32, align 4
  %MAX_S = alloca i32, align 4
  %MAX_P = alloca i32, align 4
  %MAX_E = alloca i32, align 4
  %MAX_B = alloca i32, align 4
  %H = alloca i32, align 4
  %W = alloca i32, align 4
  store i32 1024, ptr %W, align 4
  store i32 660, ptr %H, align 4
  store i32 140, ptr %MAX_B, align 4
  store i32 20, ptr %MAX_E, align 4
  store i32 220, ptr %MAX_P, align 4
  store i32 80, ptr %MAX_S, align 4
  %loadtmp = load i32, ptr %W, align 4
  %loadtmp1 = load i32, ptr %H, align 4
  call void @InitWindow(i32 %loadtmp, i32 %loadtmp1, ptr @gstr.5)
  call void @SetTargetFPS(i32 60)
  %calltmp = call i32 @rgba(i32 10, i32 14, i32 26, i32 255)
  store i32 %calltmp, ptr %c_bg, align 4
  %calltmp2 = call i32 @rgba(i32 22, i32 30, i32 50, i32 255)
  store i32 %calltmp2, ptr %c_grid, align 4
  %calltmp3 = call i32 @rgba(i32 6, i32 9, i32 18, i32 255)
  store i32 %calltmp3, ptr %c_hud, align 4
  %calltmp4 = call i32 @rgba(i32 0, i32 225, i32 255, i32 255)
  store i32 %calltmp4, ptr %c_cyan, align 4
  %calltmp5 = call i32 @rgba(i32 255, i32 210, i32 60, i32 255)
  store i32 %calltmp5, ptr %c_gold, align 4
  %calltmp6 = call i32 @rgba(i32 255, i32 60, i32 85, i32 255)
  store i32 %calltmp6, ptr %c_red, align 4
  %calltmp7 = call i32 @rgba(i32 255, i32 145, i32 45, i32 255)
  store i32 %calltmp7, ptr %c_org, align 4
  %calltmp8 = call i32 @rgba(i32 200, i32 80, i32 255, i32 255)
  store i32 %calltmp8, ptr %c_pur, align 4
  %calltmp9 = call i32 @rgba(i32 55, i32 235, i32 130, i32 255)
  store i32 %calltmp9, ptr %c_grn, align 4
  %calltmp10 = call i32 @rgba(i32 240, i32 246, i32 255, i32 255)
  store i32 %calltmp10, ptr %c_white, align 4
  %calltmp11 = call i32 @rgba(i32 125, i32 142, i32 172, i32 255)
  store i32 %calltmp11, ptr %c_dim, align 4
  store { ptr, i64, i64 } zeroinitializer, ptr %bx, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %by, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %bvx, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %bvy, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %balive, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %bteam, align 8
  %loadtmp12 = load i32, ptr %MAX_B, align 4
  call void @init_pool(ptr %bx, i32 %loadtmp12, i32 0)
  %loadtmp13 = load i32, ptr %MAX_B, align 4
  call void @init_pool(ptr %by, i32 %loadtmp13, i32 0)
  %loadtmp14 = load i32, ptr %MAX_B, align 4
  call void @init_pool(ptr %bvx, i32 %loadtmp14, i32 0)
  %loadtmp15 = load i32, ptr %MAX_B, align 4
  call void @init_pool(ptr %bvy, i32 %loadtmp15, i32 0)
  %loadtmp16 = load i32, ptr %MAX_B, align 4
  call void @init_pool(ptr %balive, i32 %loadtmp16, i32 0)
  %loadtmp17 = load i32, ptr %MAX_B, align 4
  call void @init_pool(ptr %bteam, i32 %loadtmp17, i32 0)
  store { ptr, i64, i64 } zeroinitializer, ptr %ex, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %ey, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %ehp, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %emaxhp, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %ecd, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %etype, align 8
  %loadtmp18 = load i32, ptr %MAX_E, align 4
  call void @init_pool(ptr %ex, i32 %loadtmp18, i32 0)
  %loadtmp19 = load i32, ptr %MAX_E, align 4
  call void @init_pool(ptr %ey, i32 %loadtmp19, i32 0)
  %loadtmp20 = load i32, ptr %MAX_E, align 4
  call void @init_pool(ptr %ehp, i32 %loadtmp20, i32 0)
  %loadtmp21 = load i32, ptr %MAX_E, align 4
  call void @init_pool(ptr %emaxhp, i32 %loadtmp21, i32 1)
  %loadtmp22 = load i32, ptr %MAX_E, align 4
  call void @init_pool(ptr %ecd, i32 %loadtmp22, i32 60)
  %loadtmp23 = load i32, ptr %MAX_E, align 4
  call void @init_pool(ptr %etype, i32 %loadtmp23, i32 0)
  store { ptr, i64, i64 } zeroinitializer, ptr %ppx, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %ppy, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %pvx, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %pvy, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %plife, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %pcol, align 8
  %loadtmp24 = load i32, ptr %MAX_P, align 4
  call void @init_pool(ptr %ppx, i32 %loadtmp24, i32 0)
  %loadtmp25 = load i32, ptr %MAX_P, align 4
  call void @init_pool(ptr %ppy, i32 %loadtmp25, i32 0)
  %loadtmp26 = load i32, ptr %MAX_P, align 4
  call void @init_pool(ptr %pvx, i32 %loadtmp26, i32 0)
  %loadtmp27 = load i32, ptr %MAX_P, align 4
  call void @init_pool(ptr %pvy, i32 %loadtmp27, i32 0)
  %loadtmp28 = load i32, ptr %MAX_P, align 4
  call void @init_pool(ptr %plife, i32 %loadtmp28, i32 0)
  %loadtmp29 = load i32, ptr %MAX_P, align 4
  %loadtmp30 = load i32, ptr %c_gold, align 4
  call void @init_pool(ptr %pcol, i32 %loadtmp29, i32 %loadtmp30)
  store { ptr, i64, i64 } zeroinitializer, ptr %sx_l, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %sy_l, align 8
  store { ptr, i64, i64 } zeroinitializer, ptr %ss_l, align 8
  store i32 0, ptr %si, align 4
  br label %while.cond

while.cond:                                       ; preds = %add.ov.ok, %entry
  %loadtmp31 = load i32, ptr %si, align 4
  %loadtmp32 = load i32, ptr %MAX_S, align 4
  %slt = icmp slt i32 %loadtmp31, %loadtmp32
  br i1 %slt, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %list.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %sx_l, i32 0, i32 0
  %list.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %sx_l, i32 0, i32 1
  %list.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %sx_l, i32 0, i32 2
  %loadtmp33 = load i32, ptr %W, align 4
  %calltmp34 = call i32 @GetRandomValue(i32 0, i32 %loadtmp33)
  %list.len = load i64, ptr %list.len.ptr, align 8
  %list.cap = load i64, ptr %list.cap.ptr, align 8
  %list.grow = icmp uge i64 %list.len, %list.cap
  br i1 %list.grow, label %list.grow.bb, label %list.after.grow

while.exit:                                       ; preds = %while.cond
  store i32 0, ptr %state, align 4
  %loadtmp67 = load i32, ptr %W, align 4
  %div.ismin = icmp eq i32 %loadtmp67, -2147483648
  %div.ov = and i1 %div.ismin, false
  %div.bad = or i1 false, %div.ov
  br i1 %div.bad, label %div.fail, label %div.ok

list.grow.bb:                                     ; preds = %while.body
  %0 = icmp eq i64 %list.cap, 0
  %1 = mul i64 %list.cap, 2
  %list.newcap = select i1 %0, i64 4, i64 %1
  %list.bytes = mul i64 %list.newcap, 4
  %list.olddata = load ptr, ptr %list.data.ptr, align 8
  %list.newdata = call ptr @realloc(ptr %list.olddata, i64 %list.bytes)
  store ptr %list.newdata, ptr %list.data.ptr, align 8
  store i64 %list.newcap, ptr %list.cap.ptr, align 8
  br label %list.after.grow

list.after.grow:                                  ; preds = %list.grow.bb, %while.body
  %list.data = load ptr, ptr %list.data.ptr, align 8
  %list.push.ptr = getelementptr i32, ptr %list.data, i64 %list.len
  store i32 %calltmp34, ptr %list.push.ptr, align 4
  %2 = add i64 %list.len, 1
  store i64 %2, ptr %list.len.ptr, align 8
  %list.data.ptr35 = getelementptr inbounds { ptr, i64, i64 }, ptr %sy_l, i32 0, i32 0
  %list.len.ptr36 = getelementptr inbounds { ptr, i64, i64 }, ptr %sy_l, i32 0, i32 1
  %list.cap.ptr37 = getelementptr inbounds { ptr, i64, i64 }, ptr %sy_l, i32 0, i32 2
  %loadtmp38 = load i32, ptr %H, align 4
  %calltmp39 = call i32 @GetRandomValue(i32 60, i32 %loadtmp38)
  %list.len40 = load i64, ptr %list.len.ptr36, align 8
  %list.cap41 = load i64, ptr %list.cap.ptr37, align 8
  %list.grow42 = icmp uge i64 %list.len40, %list.cap41
  br i1 %list.grow42, label %list.grow.bb43, label %list.after.grow44

list.grow.bb43:                                   ; preds = %list.after.grow
  %3 = icmp eq i64 %list.cap41, 0
  %4 = mul i64 %list.cap41, 2
  %list.newcap45 = select i1 %3, i64 4, i64 %4
  %list.bytes46 = mul i64 %list.newcap45, 4
  %list.olddata47 = load ptr, ptr %list.data.ptr35, align 8
  %list.newdata48 = call ptr @realloc(ptr %list.olddata47, i64 %list.bytes46)
  store ptr %list.newdata48, ptr %list.data.ptr35, align 8
  store i64 %list.newcap45, ptr %list.cap.ptr37, align 8
  br label %list.after.grow44

list.after.grow44:                                ; preds = %list.grow.bb43, %list.after.grow
  %list.data49 = load ptr, ptr %list.data.ptr35, align 8
  %list.push.ptr50 = getelementptr i32, ptr %list.data49, i64 %list.len40
  store i32 %calltmp39, ptr %list.push.ptr50, align 4
  %5 = add i64 %list.len40, 1
  store i64 %5, ptr %list.len.ptr36, align 8
  %list.data.ptr51 = getelementptr inbounds { ptr, i64, i64 }, ptr %ss_l, i32 0, i32 0
  %list.len.ptr52 = getelementptr inbounds { ptr, i64, i64 }, ptr %ss_l, i32 0, i32 1
  %list.cap.ptr53 = getelementptr inbounds { ptr, i64, i64 }, ptr %ss_l, i32 0, i32 2
  %calltmp54 = call i32 @GetRandomValue(i32 1, i32 3)
  %list.len55 = load i64, ptr %list.len.ptr52, align 8
  %list.cap56 = load i64, ptr %list.cap.ptr53, align 8
  %list.grow57 = icmp uge i64 %list.len55, %list.cap56
  br i1 %list.grow57, label %list.grow.bb58, label %list.after.grow59

list.grow.bb58:                                   ; preds = %list.after.grow44
  %6 = icmp eq i64 %list.cap56, 0
  %7 = mul i64 %list.cap56, 2
  %list.newcap60 = select i1 %6, i64 4, i64 %7
  %list.bytes61 = mul i64 %list.newcap60, 4
  %list.olddata62 = load ptr, ptr %list.data.ptr51, align 8
  %list.newdata63 = call ptr @realloc(ptr %list.olddata62, i64 %list.bytes61)
  store ptr %list.newdata63, ptr %list.data.ptr51, align 8
  store i64 %list.newcap60, ptr %list.cap.ptr53, align 8
  br label %list.after.grow59

list.after.grow59:                                ; preds = %list.grow.bb58, %list.after.grow44
  %list.data64 = load ptr, ptr %list.data.ptr51, align 8
  %list.push.ptr65 = getelementptr i32, ptr %list.data64, i64 %list.len55
  store i32 %calltmp54, ptr %list.push.ptr65, align 4
  %8 = add i64 %list.len55, 1
  store i64 %8, ptr %list.len.ptr52, align 8
  %loadtmp66 = load i32, ptr %si, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp66, i32 1)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

add.ov.fail:                                      ; preds = %list.after.grow59
  %9 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %list.after.grow59
  store i32 %add.val, ptr %si, align 4
  br label %while.cond

div.fail:                                         ; preds = %while.exit
  %10 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok:                                           ; preds = %while.exit
  %sdiv = sdiv i32 %loadtmp67, 2
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %sdiv, i32 16)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

sub.ov.fail:                                      ; preds = %div.ok
  %11 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %div.ok
  store i32 %sub.val, ptr %px, align 4
  %loadtmp68 = load i32, ptr %H, align 4
  %div.ismin69 = icmp eq i32 %loadtmp68, -2147483648
  %div.ov70 = and i1 %div.ismin69, false
  %div.bad71 = or i1 false, %div.ov70
  br i1 %div.bad71, label %div.fail72, label %div.ok73

div.fail72:                                       ; preds = %sub.ov.ok
  %12 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok73:                                         ; preds = %sub.ov.ok
  %sdiv74 = sdiv i32 %loadtmp68, 2
  %sub.ov.res75 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %sdiv74, i32 16)
  %sub.val76 = extractvalue { i32, i1 } %sub.ov.res75, 0
  %sub.ov.flag77 = extractvalue { i32, i1 } %sub.ov.res75, 1
  br i1 %sub.ov.flag77, label %sub.ov.fail78, label %sub.ov.ok79

sub.ov.fail78:                                    ; preds = %div.ok73
  %13 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok79:                                      ; preds = %div.ok73
  store i32 %sub.val76, ptr %py, align 4
  store i32 100, ptr %php, align 4
  store i32 90, ptr %shield, align 4
  store i32 0, ptr %triple, align 4
  store i32 0, ptr %dash_cd, align 4
  store i32 0, ptr %reload, align 4
  store i32 0, ptr %kills, align 4
  store i32 1, ptr %wave, align 4
  store i32 30, ptr %spawn_t, align 4
  store i32 0, ptr %shake, align 4
  store i32 0, ptr %flash, align 4
  store i32 0, ptr %aim_dx, align 4
  store i32 -13, ptr %aim_dy, align 4
  store i32 0, ptr %boss_hp, align 4
  store i32 60, ptr %boss_max, align 4
  %loadtmp80 = load i32, ptr %W, align 4
  %div.ismin81 = icmp eq i32 %loadtmp80, -2147483648
  %div.ov82 = and i1 %div.ismin81, false
  %div.bad83 = or i1 false, %div.ov82
  br i1 %div.bad83, label %div.fail84, label %div.ok85

div.fail84:                                       ; preds = %sub.ov.ok79
  %14 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok85:                                         ; preds = %sub.ov.ok79
  %sdiv86 = sdiv i32 %loadtmp80, 2
  %sub.ov.res87 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %sdiv86, i32 50)
  %sub.val88 = extractvalue { i32, i1 } %sub.ov.res87, 0
  %sub.ov.flag89 = extractvalue { i32, i1 } %sub.ov.res87, 1
  br i1 %sub.ov.flag89, label %sub.ov.fail90, label %sub.ov.ok91

sub.ov.fail90:                                    ; preds = %div.ok85
  %15 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok91:                                      ; preds = %div.ok85
  store i32 %sub.val88, ptr %boss_x, align 4
  store i32 110, ptr %boss_y, align 4
  store i32 3, ptr %boss_dir, align 4
  store i32 50, ptr %boss_cd, align 4
  store i32 2, ptr %next_boss_wave, align 4
  store i32 0, ptr %pu_on, align 4
  store i32 0, ptr %pu_x, align 4
  store i32 0, ptr %pu_y, align 4
  store i32 0, ptr %pu_k, align 4
  br label %while.cond92

while.cond92:                                     ; preds = %if.end3772, %sub.ov.ok91
  %calltmp95 = call i1 @WindowShouldClose()
  %eq = icmp eq i1 %calltmp95, false
  br i1 %eq, label %while.body93, label %while.exit94

while.body93:                                     ; preds = %while.cond92
  store i32 0, ptr %si, align 4
  br label %while.cond96

while.exit94:                                     ; preds = %while.cond92
  call void @CloseWindow()
  %retdrop.data.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %etype, i32 0, i32 0
  %retdrop.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %etype, i32 0, i32 1
  %retdrop.cap.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %etype, i32 0, i32 2
  %retdrop.data = load ptr, ptr %retdrop.data.ptr, align 8
  %retdrop.isnull = icmp eq ptr %retdrop.data, null
  br i1 %retdrop.isnull, label %retdrop.done, label %retdrop.free

while.cond96:                                     ; preds = %add.ov.ok184, %while.body93
  %loadtmp99 = load i32, ptr %si, align 4
  %loadtmp100 = load i32, ptr %MAX_S, align 4
  %slt101 = icmp slt i32 %loadtmp99, %loadtmp100
  br i1 %slt101, label %while.body97, label %while.exit98

while.body97:                                     ; preds = %while.cond96
  %loadtmp102 = load { ptr, i64, i64 }, ptr %sy_l, align 8
  %loadtmp103 = load i32, ptr %si, align 4
  %sext = sext i32 %loadtmp103 to i64
  store { ptr, i64, i64 } %loadtmp102, ptr %list.addr.tmp, align 8
  %list.addr.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp, i32 0, i32 1
  %list.addr.len = load i64, ptr %list.addr.len.ptr, align 8
  %list.addr.neg = icmp slt i64 %sext, 0
  %list.addr.oob = icmp sge i64 %sext, %list.addr.len
  %list.addr.bad = or i1 %list.addr.neg, %list.addr.oob
  br i1 %list.addr.bad, label %list.addr.fail, label %list.addr.ok

while.exit98:                                     ; preds = %while.cond96
  %loadtmp185 = load i32, ptr %state, align 4
  %eq186 = icmp eq i32 %loadtmp185, 0
  br i1 %eq186, label %if.then187, label %if.else

list.addr.fail:                                   ; preds = %while.body97
  %16 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok:                                     ; preds = %while.body97
  %list.data.ptr104 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp, i32 0, i32 0
  %list.data105 = load ptr, ptr %list.data.ptr104, align 8
  %list.elem.ptr = getelementptr i32, ptr %list.data105, i64 %sext
  %loadtmp106 = load { ptr, i64, i64 }, ptr %sy_l, align 8
  %loadtmp107 = load i32, ptr %si, align 4
  %sext108 = sext i32 %loadtmp107 to i64
  store { ptr, i64, i64 } %loadtmp106, ptr %list.tmp, align 8
  %list.idx.len.ptr = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp, i32 0, i32 1
  %list.idx.len = load i64, ptr %list.idx.len.ptr, align 8
  %list.idx.neg = icmp slt i64 %sext108, 0
  %list.idx.oob = icmp sge i64 %sext108, %list.idx.len
  %list.idx.bad = or i1 %list.idx.neg, %list.idx.oob
  br i1 %list.idx.bad, label %list.idx.fail, label %list.idx.ok

list.idx.fail:                                    ; preds = %list.addr.ok
  %17 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok:                                      ; preds = %list.addr.ok
  %list.data.ptr109 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp, i32 0, i32 0
  %list.data110 = load ptr, ptr %list.data.ptr109, align 8
  %list.elem.ptr111 = getelementptr i32, ptr %list.data110, i64 %sext108
  %loadtmp112 = load i32, ptr %list.elem.ptr111, align 4
  %loadtmp113 = load { ptr, i64, i64 }, ptr %ss_l, align 8
  %loadtmp114 = load i32, ptr %si, align 4
  %sext115 = sext i32 %loadtmp114 to i64
  store { ptr, i64, i64 } %loadtmp113, ptr %list.tmp116, align 8
  %list.idx.len.ptr117 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp116, i32 0, i32 1
  %list.idx.len118 = load i64, ptr %list.idx.len.ptr117, align 8
  %list.idx.neg119 = icmp slt i64 %sext115, 0
  %list.idx.oob120 = icmp sge i64 %sext115, %list.idx.len118
  %list.idx.bad121 = or i1 %list.idx.neg119, %list.idx.oob120
  br i1 %list.idx.bad121, label %list.idx.fail122, label %list.idx.ok123

list.idx.fail122:                                 ; preds = %list.idx.ok
  %18 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok123:                                   ; preds = %list.idx.ok
  %list.data.ptr124 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp116, i32 0, i32 0
  %list.data125 = load ptr, ptr %list.data.ptr124, align 8
  %list.elem.ptr126 = getelementptr i32, ptr %list.data125, i64 %sext115
  %loadtmp127 = load i32, ptr %list.elem.ptr126, align 4
  %add.ov.res128 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp112, i32 %loadtmp127)
  %add.val129 = extractvalue { i32, i1 } %add.ov.res128, 0
  %add.ov.flag130 = extractvalue { i32, i1 } %add.ov.res128, 1
  br i1 %add.ov.flag130, label %add.ov.fail131, label %add.ov.ok132

add.ov.fail131:                                   ; preds = %list.idx.ok123
  %19 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok132:                                     ; preds = %list.idx.ok123
  store i32 %add.val129, ptr %list.elem.ptr, align 4
  %loadtmp133 = load { ptr, i64, i64 }, ptr %sy_l, align 8
  %loadtmp134 = load i32, ptr %si, align 4
  %sext135 = sext i32 %loadtmp134 to i64
  store { ptr, i64, i64 } %loadtmp133, ptr %list.tmp136, align 8
  %list.idx.len.ptr137 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp136, i32 0, i32 1
  %list.idx.len138 = load i64, ptr %list.idx.len.ptr137, align 8
  %list.idx.neg139 = icmp slt i64 %sext135, 0
  %list.idx.oob140 = icmp sge i64 %sext135, %list.idx.len138
  %list.idx.bad141 = or i1 %list.idx.neg139, %list.idx.oob140
  br i1 %list.idx.bad141, label %list.idx.fail142, label %list.idx.ok143

list.idx.fail142:                                 ; preds = %add.ov.ok132
  %20 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok143:                                   ; preds = %add.ov.ok132
  %list.data.ptr144 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp136, i32 0, i32 0
  %list.data145 = load ptr, ptr %list.data.ptr144, align 8
  %list.elem.ptr146 = getelementptr i32, ptr %list.data145, i64 %sext135
  %loadtmp147 = load i32, ptr %list.elem.ptr146, align 4
  %loadtmp148 = load i32, ptr %H, align 4
  %sgt = icmp sgt i32 %loadtmp147, %loadtmp148
  br i1 %sgt, label %if.then, label %if.end

if.then:                                          ; preds = %list.idx.ok143
  %loadtmp149 = load { ptr, i64, i64 }, ptr %sy_l, align 8
  %loadtmp150 = load i32, ptr %si, align 4
  %sext151 = sext i32 %loadtmp150 to i64
  store { ptr, i64, i64 } %loadtmp149, ptr %list.addr.tmp152, align 8
  %list.addr.len.ptr153 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp152, i32 0, i32 1
  %list.addr.len154 = load i64, ptr %list.addr.len.ptr153, align 8
  %list.addr.neg155 = icmp slt i64 %sext151, 0
  %list.addr.oob156 = icmp sge i64 %sext151, %list.addr.len154
  %list.addr.bad157 = or i1 %list.addr.neg155, %list.addr.oob156
  br i1 %list.addr.bad157, label %list.addr.fail158, label %list.addr.ok159

if.end:                                           ; preds = %list.addr.ok173, %list.idx.ok143
  %loadtmp179 = load i32, ptr %si, align 4
  %add.ov.res180 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp179, i32 1)
  %add.val181 = extractvalue { i32, i1 } %add.ov.res180, 0
  %add.ov.flag182 = extractvalue { i32, i1 } %add.ov.res180, 1
  br i1 %add.ov.flag182, label %add.ov.fail183, label %add.ov.ok184

list.addr.fail158:                                ; preds = %if.then
  %21 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok159:                                  ; preds = %if.then
  %list.data.ptr160 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp152, i32 0, i32 0
  %list.data161 = load ptr, ptr %list.data.ptr160, align 8
  %list.elem.ptr162 = getelementptr i32, ptr %list.data161, i64 %sext151
  store i32 60, ptr %list.elem.ptr162, align 4
  %loadtmp163 = load { ptr, i64, i64 }, ptr %sx_l, align 8
  %loadtmp164 = load i32, ptr %si, align 4
  %sext165 = sext i32 %loadtmp164 to i64
  store { ptr, i64, i64 } %loadtmp163, ptr %list.addr.tmp166, align 8
  %list.addr.len.ptr167 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp166, i32 0, i32 1
  %list.addr.len168 = load i64, ptr %list.addr.len.ptr167, align 8
  %list.addr.neg169 = icmp slt i64 %sext165, 0
  %list.addr.oob170 = icmp sge i64 %sext165, %list.addr.len168
  %list.addr.bad171 = or i1 %list.addr.neg169, %list.addr.oob170
  br i1 %list.addr.bad171, label %list.addr.fail172, label %list.addr.ok173

list.addr.fail172:                                ; preds = %list.addr.ok159
  %22 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok173:                                  ; preds = %list.addr.ok159
  %list.data.ptr174 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp166, i32 0, i32 0
  %list.data175 = load ptr, ptr %list.data.ptr174, align 8
  %list.elem.ptr176 = getelementptr i32, ptr %list.data175, i64 %sext165
  %loadtmp177 = load i32, ptr %W, align 4
  %calltmp178 = call i32 @GetRandomValue(i32 0, i32 %loadtmp177)
  store i32 %calltmp178, ptr %list.elem.ptr176, align 4
  br label %if.end

add.ov.fail183:                                   ; preds = %if.end
  %23 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok184:                                     ; preds = %if.end
  store i32 %add.val181, ptr %si, align 4
  br label %while.cond96

if.then187:                                       ; preds = %while.exit98
  %calltmp189 = call i1 @IsKeyPressed(i32 257)
  br i1 %calltmp189, label %lor.end, label %lor.rhs

if.else:                                          ; preds = %while.exit98
  %loadtmp302 = load i32, ptr %state, align 4
  %eq303 = icmp eq i32 %loadtmp302, 1
  br i1 %eq303, label %if.then304, label %if.else305

if.end188:                                        ; preds = %if.end306, %if.end196
  store i32 0, ptr %sx, align 4
  store i32 0, ptr %sy, align 4
  %loadtmp2428 = load i32, ptr %shake, align 4
  %sgt2429 = icmp sgt i32 %loadtmp2428, 0
  br i1 %sgt2429, label %if.then2430, label %if.end2431

lor.rhs:                                          ; preds = %if.then187
  %calltmp190 = call i1 @IsKeyPressed(i32 32)
  br label %lor.end

lor.end:                                          ; preds = %lor.rhs, %if.then187
  %lor.val = phi i1 [ true, %if.then187 ], [ %calltmp190, %lor.rhs ]
  br i1 %lor.val, label %lor.end192, label %lor.rhs191

lor.rhs191:                                       ; preds = %lor.end
  %calltmp193 = call i1 @IsMouseButtonPressed(i32 0)
  br label %lor.end192

lor.end192:                                       ; preds = %lor.rhs191, %lor.end
  %lor.val194 = phi i1 [ true, %lor.end ], [ %calltmp193, %lor.rhs191 ]
  br i1 %lor.val194, label %if.then195, label %if.end196

if.then195:                                       ; preds = %lor.end192
  %loadtmp197 = load i32, ptr %W, align 4
  %div.ismin198 = icmp eq i32 %loadtmp197, -2147483648
  %div.ov199 = and i1 %div.ismin198, false
  %div.bad200 = or i1 false, %div.ov199
  br i1 %div.bad200, label %div.fail201, label %div.ok202

if.end196:                                        ; preds = %while.exit270, %lor.end192
  br label %if.end188

div.fail201:                                      ; preds = %if.then195
  %24 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok202:                                        ; preds = %if.then195
  %sdiv203 = sdiv i32 %loadtmp197, 2
  %sub.ov.res204 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %sdiv203, i32 16)
  %sub.val205 = extractvalue { i32, i1 } %sub.ov.res204, 0
  %sub.ov.flag206 = extractvalue { i32, i1 } %sub.ov.res204, 1
  br i1 %sub.ov.flag206, label %sub.ov.fail207, label %sub.ov.ok208

sub.ov.fail207:                                   ; preds = %div.ok202
  %25 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok208:                                     ; preds = %div.ok202
  store i32 %sub.val205, ptr %px, align 4
  %loadtmp209 = load i32, ptr %H, align 4
  %div.ismin210 = icmp eq i32 %loadtmp209, -2147483648
  %div.ov211 = and i1 %div.ismin210, false
  %div.bad212 = or i1 false, %div.ov211
  br i1 %div.bad212, label %div.fail213, label %div.ok214

div.fail213:                                      ; preds = %sub.ov.ok208
  %26 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok214:                                        ; preds = %sub.ov.ok208
  %sdiv215 = sdiv i32 %loadtmp209, 2
  store i32 %sdiv215, ptr %py, align 4
  store i32 100, ptr %php, align 4
  store i32 90, ptr %shield, align 4
  store i32 0, ptr %triple, align 4
  store i32 0, ptr %dash_cd, align 4
  store i32 0, ptr %reload, align 4
  store i32 0, ptr %kills, align 4
  store i32 1, ptr %wave, align 4
  store i32 20, ptr %spawn_t, align 4
  store i32 0, ptr %shake, align 4
  store i32 0, ptr %flash, align 4
  store i32 0, ptr %boss_hp, align 4
  store i32 2, ptr %next_boss_wave, align 4
  store i32 0, ptr %pu_on, align 4
  store i32 0, ptr %k, align 4
  br label %while.cond216

while.cond216:                                    ; preds = %add.ov.ok241, %div.ok214
  %loadtmp219 = load i32, ptr %k, align 4
  %loadtmp220 = load i32, ptr %MAX_B, align 4
  %slt221 = icmp slt i32 %loadtmp219, %loadtmp220
  br i1 %slt221, label %while.body217, label %while.exit218

while.body217:                                    ; preds = %while.cond216
  %loadtmp222 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp223 = load i32, ptr %k, align 4
  %sext224 = sext i32 %loadtmp223 to i64
  store { ptr, i64, i64 } %loadtmp222, ptr %list.addr.tmp225, align 8
  %list.addr.len.ptr226 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp225, i32 0, i32 1
  %list.addr.len227 = load i64, ptr %list.addr.len.ptr226, align 8
  %list.addr.neg228 = icmp slt i64 %sext224, 0
  %list.addr.oob229 = icmp sge i64 %sext224, %list.addr.len227
  %list.addr.bad230 = or i1 %list.addr.neg228, %list.addr.oob229
  br i1 %list.addr.bad230, label %list.addr.fail231, label %list.addr.ok232

while.exit218:                                    ; preds = %while.cond216
  store i32 0, ptr %k, align 4
  br label %while.cond242

list.addr.fail231:                                ; preds = %while.body217
  %27 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok232:                                  ; preds = %while.body217
  %list.data.ptr233 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp225, i32 0, i32 0
  %list.data234 = load ptr, ptr %list.data.ptr233, align 8
  %list.elem.ptr235 = getelementptr i32, ptr %list.data234, i64 %sext224
  store i32 0, ptr %list.elem.ptr235, align 4
  %loadtmp236 = load i32, ptr %k, align 4
  %add.ov.res237 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp236, i32 1)
  %add.val238 = extractvalue { i32, i1 } %add.ov.res237, 0
  %add.ov.flag239 = extractvalue { i32, i1 } %add.ov.res237, 1
  br i1 %add.ov.flag239, label %add.ov.fail240, label %add.ov.ok241

add.ov.fail240:                                   ; preds = %list.addr.ok232
  %28 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok241:                                     ; preds = %list.addr.ok232
  store i32 %add.val238, ptr %k, align 4
  br label %while.cond216

while.cond242:                                    ; preds = %add.ov.ok267, %while.exit218
  %loadtmp245 = load i32, ptr %k, align 4
  %loadtmp246 = load i32, ptr %MAX_E, align 4
  %slt247 = icmp slt i32 %loadtmp245, %loadtmp246
  br i1 %slt247, label %while.body243, label %while.exit244

while.body243:                                    ; preds = %while.cond242
  %loadtmp248 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp249 = load i32, ptr %k, align 4
  %sext250 = sext i32 %loadtmp249 to i64
  store { ptr, i64, i64 } %loadtmp248, ptr %list.addr.tmp251, align 8
  %list.addr.len.ptr252 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp251, i32 0, i32 1
  %list.addr.len253 = load i64, ptr %list.addr.len.ptr252, align 8
  %list.addr.neg254 = icmp slt i64 %sext250, 0
  %list.addr.oob255 = icmp sge i64 %sext250, %list.addr.len253
  %list.addr.bad256 = or i1 %list.addr.neg254, %list.addr.oob255
  br i1 %list.addr.bad256, label %list.addr.fail257, label %list.addr.ok258

while.exit244:                                    ; preds = %while.cond242
  store i32 0, ptr %k, align 4
  br label %while.cond268

list.addr.fail257:                                ; preds = %while.body243
  %29 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok258:                                  ; preds = %while.body243
  %list.data.ptr259 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp251, i32 0, i32 0
  %list.data260 = load ptr, ptr %list.data.ptr259, align 8
  %list.elem.ptr261 = getelementptr i32, ptr %list.data260, i64 %sext250
  store i32 0, ptr %list.elem.ptr261, align 4
  %loadtmp262 = load i32, ptr %k, align 4
  %add.ov.res263 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp262, i32 1)
  %add.val264 = extractvalue { i32, i1 } %add.ov.res263, 0
  %add.ov.flag265 = extractvalue { i32, i1 } %add.ov.res263, 1
  br i1 %add.ov.flag265, label %add.ov.fail266, label %add.ov.ok267

add.ov.fail266:                                   ; preds = %list.addr.ok258
  %30 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok267:                                     ; preds = %list.addr.ok258
  store i32 %add.val264, ptr %k, align 4
  br label %while.cond242

while.cond268:                                    ; preds = %add.ov.ok293, %while.exit244
  %loadtmp271 = load i32, ptr %k, align 4
  %loadtmp272 = load i32, ptr %MAX_P, align 4
  %slt273 = icmp slt i32 %loadtmp271, %loadtmp272
  br i1 %slt273, label %while.body269, label %while.exit270

while.body269:                                    ; preds = %while.cond268
  %loadtmp274 = load { ptr, i64, i64 }, ptr %plife, align 8
  %loadtmp275 = load i32, ptr %k, align 4
  %sext276 = sext i32 %loadtmp275 to i64
  store { ptr, i64, i64 } %loadtmp274, ptr %list.addr.tmp277, align 8
  %list.addr.len.ptr278 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp277, i32 0, i32 1
  %list.addr.len279 = load i64, ptr %list.addr.len.ptr278, align 8
  %list.addr.neg280 = icmp slt i64 %sext276, 0
  %list.addr.oob281 = icmp sge i64 %sext276, %list.addr.len279
  %list.addr.bad282 = or i1 %list.addr.neg280, %list.addr.oob281
  br i1 %list.addr.bad282, label %list.addr.fail283, label %list.addr.ok284

while.exit270:                                    ; preds = %while.cond268
  %loadtmp294 = load i32, ptr %W, align 4
  %loadtmp295 = load i32, ptr %H, align 4
  %loadtmp296 = load i32, ptr %wave, align 4
  %loadtmp297 = load i32, ptr %MAX_E, align 4
  call void @spawn_enemy(ptr %ex, ptr %ey, ptr %ehp, ptr %emaxhp, ptr %ecd, ptr %etype, i32 %loadtmp294, i32 %loadtmp295, i32 %loadtmp296, i32 %loadtmp297)
  %loadtmp298 = load i32, ptr %W, align 4
  %loadtmp299 = load i32, ptr %H, align 4
  %loadtmp300 = load i32, ptr %wave, align 4
  %loadtmp301 = load i32, ptr %MAX_E, align 4
  call void @spawn_enemy(ptr %ex, ptr %ey, ptr %ehp, ptr %emaxhp, ptr %ecd, ptr %etype, i32 %loadtmp298, i32 %loadtmp299, i32 %loadtmp300, i32 %loadtmp301)
  store i32 1, ptr %state, align 4
  br label %if.end196

list.addr.fail283:                                ; preds = %while.body269
  %31 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok284:                                  ; preds = %while.body269
  %list.data.ptr285 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp277, i32 0, i32 0
  %list.data286 = load ptr, ptr %list.data.ptr285, align 8
  %list.elem.ptr287 = getelementptr i32, ptr %list.data286, i64 %sext276
  store i32 0, ptr %list.elem.ptr287, align 4
  %loadtmp288 = load i32, ptr %k, align 4
  %add.ov.res289 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp288, i32 1)
  %add.val290 = extractvalue { i32, i1 } %add.ov.res289, 0
  %add.ov.flag291 = extractvalue { i32, i1 } %add.ov.res289, 1
  br i1 %add.ov.flag291, label %add.ov.fail292, label %add.ov.ok293

add.ov.fail292:                                   ; preds = %list.addr.ok284
  %32 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok293:                                     ; preds = %list.addr.ok284
  store i32 %add.val290, ptr %k, align 4
  br label %while.cond268

if.then304:                                       ; preds = %if.else
  %calltmp307 = call i1 @IsKeyPressed(i32 80)
  br i1 %calltmp307, label %if.then308, label %if.end309

if.else305:                                       ; preds = %if.else
  %loadtmp2401 = load i32, ptr %state, align 4
  %eq2402 = icmp eq i32 %loadtmp2401, 2
  br i1 %eq2402, label %if.then2403, label %if.else2404

if.end306:                                        ; preds = %if.end2405, %if.end2400
  br label %if.end188

if.then308:                                       ; preds = %if.then304
  store i32 2, ptr %state, align 4
  br label %if.end309

if.end309:                                        ; preds = %if.then308, %if.then304
  %loadtmp310 = load i32, ptr %shake, align 4
  %sgt311 = icmp sgt i32 %loadtmp310, 0
  br i1 %sgt311, label %if.then312, label %if.end313

if.then312:                                       ; preds = %if.end309
  %loadtmp314 = load i32, ptr %shake, align 4
  %sub.ov.res315 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp314, i32 1)
  %sub.val316 = extractvalue { i32, i1 } %sub.ov.res315, 0
  %sub.ov.flag317 = extractvalue { i32, i1 } %sub.ov.res315, 1
  br i1 %sub.ov.flag317, label %sub.ov.fail318, label %sub.ov.ok319

if.end313:                                        ; preds = %sub.ov.ok319, %if.end309
  %loadtmp320 = load i32, ptr %flash, align 4
  %sgt321 = icmp sgt i32 %loadtmp320, 0
  br i1 %sgt321, label %if.then322, label %if.end323

sub.ov.fail318:                                   ; preds = %if.then312
  %33 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok319:                                     ; preds = %if.then312
  store i32 %sub.val316, ptr %shake, align 4
  br label %if.end313

if.then322:                                       ; preds = %if.end313
  %loadtmp324 = load i32, ptr %flash, align 4
  %sub.ov.res325 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp324, i32 1)
  %sub.val326 = extractvalue { i32, i1 } %sub.ov.res325, 0
  %sub.ov.flag327 = extractvalue { i32, i1 } %sub.ov.res325, 1
  br i1 %sub.ov.flag327, label %sub.ov.fail328, label %sub.ov.ok329

if.end323:                                        ; preds = %sub.ov.ok329, %if.end313
  %loadtmp330 = load i32, ptr %reload, align 4
  %sgt331 = icmp sgt i32 %loadtmp330, 0
  br i1 %sgt331, label %if.then332, label %if.end333

sub.ov.fail328:                                   ; preds = %if.then322
  %34 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok329:                                     ; preds = %if.then322
  store i32 %sub.val326, ptr %flash, align 4
  br label %if.end323

if.then332:                                       ; preds = %if.end323
  %loadtmp334 = load i32, ptr %reload, align 4
  %sub.ov.res335 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp334, i32 1)
  %sub.val336 = extractvalue { i32, i1 } %sub.ov.res335, 0
  %sub.ov.flag337 = extractvalue { i32, i1 } %sub.ov.res335, 1
  br i1 %sub.ov.flag337, label %sub.ov.fail338, label %sub.ov.ok339

if.end333:                                        ; preds = %sub.ov.ok339, %if.end323
  %loadtmp340 = load i32, ptr %shield, align 4
  %sgt341 = icmp sgt i32 %loadtmp340, 0
  br i1 %sgt341, label %if.then342, label %if.end343

sub.ov.fail338:                                   ; preds = %if.then332
  %35 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok339:                                     ; preds = %if.then332
  store i32 %sub.val336, ptr %reload, align 4
  br label %if.end333

if.then342:                                       ; preds = %if.end333
  %loadtmp344 = load i32, ptr %shield, align 4
  %sub.ov.res345 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp344, i32 1)
  %sub.val346 = extractvalue { i32, i1 } %sub.ov.res345, 0
  %sub.ov.flag347 = extractvalue { i32, i1 } %sub.ov.res345, 1
  br i1 %sub.ov.flag347, label %sub.ov.fail348, label %sub.ov.ok349

if.end343:                                        ; preds = %sub.ov.ok349, %if.end333
  %loadtmp350 = load i32, ptr %triple, align 4
  %sgt351 = icmp sgt i32 %loadtmp350, 0
  br i1 %sgt351, label %if.then352, label %if.end353

sub.ov.fail348:                                   ; preds = %if.then342
  %36 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok349:                                     ; preds = %if.then342
  store i32 %sub.val346, ptr %shield, align 4
  br label %if.end343

if.then352:                                       ; preds = %if.end343
  %loadtmp354 = load i32, ptr %triple, align 4
  %sub.ov.res355 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp354, i32 1)
  %sub.val356 = extractvalue { i32, i1 } %sub.ov.res355, 0
  %sub.ov.flag357 = extractvalue { i32, i1 } %sub.ov.res355, 1
  br i1 %sub.ov.flag357, label %sub.ov.fail358, label %sub.ov.ok359

if.end353:                                        ; preds = %sub.ov.ok359, %if.end343
  %loadtmp360 = load i32, ptr %dash_cd, align 4
  %sgt361 = icmp sgt i32 %loadtmp360, 0
  br i1 %sgt361, label %if.then362, label %if.end363

sub.ov.fail358:                                   ; preds = %if.then352
  %37 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok359:                                     ; preds = %if.then352
  store i32 %sub.val356, ptr %triple, align 4
  br label %if.end353

if.then362:                                       ; preds = %if.end353
  %loadtmp364 = load i32, ptr %dash_cd, align 4
  %sub.ov.res365 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp364, i32 1)
  %sub.val366 = extractvalue { i32, i1 } %sub.ov.res365, 0
  %sub.ov.flag367 = extractvalue { i32, i1 } %sub.ov.res365, 1
  br i1 %sub.ov.flag367, label %sub.ov.fail368, label %sub.ov.ok369

if.end363:                                        ; preds = %sub.ov.ok369, %if.end353
  store i32 5, ptr %spd, align 4
  %calltmp370 = call i1 @IsKeyPressed(i32 340)
  br i1 %calltmp370, label %lor.end372, label %lor.rhs371

sub.ov.fail368:                                   ; preds = %if.then362
  %38 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok369:                                     ; preds = %if.then362
  store i32 %sub.val366, ptr %dash_cd, align 4
  br label %if.end363

lor.rhs371:                                       ; preds = %if.end363
  %calltmp373 = call i1 @IsKeyPressed(i32 344)
  br label %lor.end372

lor.end372:                                       ; preds = %lor.rhs371, %if.end363
  %lor.val374 = phi i1 [ true, %if.end363 ], [ %calltmp373, %lor.rhs371 ]
  br i1 %lor.val374, label %land.rhs, label %land.end

land.rhs:                                         ; preds = %lor.end372
  %loadtmp375 = load i32, ptr %dash_cd, align 4
  %sle = icmp sle i32 %loadtmp375, 0
  br label %land.end

land.end:                                         ; preds = %land.rhs, %lor.end372
  %land.val = phi i1 [ false, %lor.end372 ], [ %sle, %land.rhs ]
  br i1 %land.val, label %if.then376, label %if.end377

if.then376:                                       ; preds = %land.end
  store i32 52, ptr %spd, align 4
  store i32 90, ptr %dash_cd, align 4
  %loadtmp378 = load i32, ptr %shield, align 4
  %add.ov.res379 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp378, i32 20)
  %add.val380 = extractvalue { i32, i1 } %add.ov.res379, 0
  %add.ov.flag381 = extractvalue { i32, i1 } %add.ov.res379, 1
  br i1 %add.ov.flag381, label %add.ov.fail382, label %add.ov.ok383

if.end377:                                        ; preds = %add.ov.ok396, %land.end
  store i32 0, ptr %mx, align 4
  store i32 0, ptr %my, align 4
  %calltmp399 = call i1 @IsKeyDown(i32 65)
  br i1 %calltmp399, label %lor.end401, label %lor.rhs400

add.ov.fail382:                                   ; preds = %if.then376
  %39 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok383:                                     ; preds = %if.then376
  %calltmp384 = call i32 @clamp_i(i32 %add.val380, i32 0, i32 300)
  store i32 %calltmp384, ptr %shield, align 4
  %loadtmp385 = load i32, ptr %px, align 4
  %add.ov.res386 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp385, i32 16)
  %add.val387 = extractvalue { i32, i1 } %add.ov.res386, 0
  %add.ov.flag388 = extractvalue { i32, i1 } %add.ov.res386, 1
  br i1 %add.ov.flag388, label %add.ov.fail389, label %add.ov.ok390

add.ov.fail389:                                   ; preds = %add.ov.ok383
  %40 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok390:                                     ; preds = %add.ov.ok383
  %loadtmp391 = load i32, ptr %py, align 4
  %add.ov.res392 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp391, i32 16)
  %add.val393 = extractvalue { i32, i1 } %add.ov.res392, 0
  %add.ov.flag394 = extractvalue { i32, i1 } %add.ov.res392, 1
  br i1 %add.ov.flag394, label %add.ov.fail395, label %add.ov.ok396

add.ov.fail395:                                   ; preds = %add.ov.ok390
  %41 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok396:                                     ; preds = %add.ov.ok390
  %loadtmp397 = load i32, ptr %c_cyan, align 4
  %loadtmp398 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %add.val387, i32 %add.val393, i32 18, i32 %loadtmp397, i32 %loadtmp398)
  br label %if.end377

lor.rhs400:                                       ; preds = %if.end377
  %calltmp402 = call i1 @IsKeyDown(i32 263)
  br label %lor.end401

lor.end401:                                       ; preds = %lor.rhs400, %if.end377
  %lor.val403 = phi i1 [ true, %if.end377 ], [ %calltmp402, %lor.rhs400 ]
  br i1 %lor.val403, label %if.then404, label %if.end405

if.then404:                                       ; preds = %lor.end401
  %loadtmp406 = load i32, ptr %mx, align 4
  %loadtmp407 = load i32, ptr %spd, align 4
  %sub.ov.res408 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp406, i32 %loadtmp407)
  %sub.val409 = extractvalue { i32, i1 } %sub.ov.res408, 0
  %sub.ov.flag410 = extractvalue { i32, i1 } %sub.ov.res408, 1
  br i1 %sub.ov.flag410, label %sub.ov.fail411, label %sub.ov.ok412

if.end405:                                        ; preds = %sub.ov.ok412, %lor.end401
  %calltmp413 = call i1 @IsKeyDown(i32 68)
  br i1 %calltmp413, label %lor.end415, label %lor.rhs414

sub.ov.fail411:                                   ; preds = %if.then404
  %42 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok412:                                     ; preds = %if.then404
  store i32 %sub.val409, ptr %mx, align 4
  br label %if.end405

lor.rhs414:                                       ; preds = %if.end405
  %calltmp416 = call i1 @IsKeyDown(i32 262)
  br label %lor.end415

lor.end415:                                       ; preds = %lor.rhs414, %if.end405
  %lor.val417 = phi i1 [ true, %if.end405 ], [ %calltmp416, %lor.rhs414 ]
  br i1 %lor.val417, label %if.then418, label %if.end419

if.then418:                                       ; preds = %lor.end415
  %loadtmp420 = load i32, ptr %mx, align 4
  %loadtmp421 = load i32, ptr %spd, align 4
  %add.ov.res422 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp420, i32 %loadtmp421)
  %add.val423 = extractvalue { i32, i1 } %add.ov.res422, 0
  %add.ov.flag424 = extractvalue { i32, i1 } %add.ov.res422, 1
  br i1 %add.ov.flag424, label %add.ov.fail425, label %add.ov.ok426

if.end419:                                        ; preds = %add.ov.ok426, %lor.end415
  %calltmp427 = call i1 @IsKeyDown(i32 87)
  br i1 %calltmp427, label %lor.end429, label %lor.rhs428

add.ov.fail425:                                   ; preds = %if.then418
  %43 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok426:                                     ; preds = %if.then418
  store i32 %add.val423, ptr %mx, align 4
  br label %if.end419

lor.rhs428:                                       ; preds = %if.end419
  %calltmp430 = call i1 @IsKeyDown(i32 265)
  br label %lor.end429

lor.end429:                                       ; preds = %lor.rhs428, %if.end419
  %lor.val431 = phi i1 [ true, %if.end419 ], [ %calltmp430, %lor.rhs428 ]
  br i1 %lor.val431, label %if.then432, label %if.end433

if.then432:                                       ; preds = %lor.end429
  %loadtmp434 = load i32, ptr %my, align 4
  %loadtmp435 = load i32, ptr %spd, align 4
  %sub.ov.res436 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp434, i32 %loadtmp435)
  %sub.val437 = extractvalue { i32, i1 } %sub.ov.res436, 0
  %sub.ov.flag438 = extractvalue { i32, i1 } %sub.ov.res436, 1
  br i1 %sub.ov.flag438, label %sub.ov.fail439, label %sub.ov.ok440

if.end433:                                        ; preds = %sub.ov.ok440, %lor.end429
  %calltmp441 = call i1 @IsKeyDown(i32 83)
  br i1 %calltmp441, label %lor.end443, label %lor.rhs442

sub.ov.fail439:                                   ; preds = %if.then432
  %44 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok440:                                     ; preds = %if.then432
  store i32 %sub.val437, ptr %my, align 4
  br label %if.end433

lor.rhs442:                                       ; preds = %if.end433
  %calltmp444 = call i1 @IsKeyDown(i32 264)
  br label %lor.end443

lor.end443:                                       ; preds = %lor.rhs442, %if.end433
  %lor.val445 = phi i1 [ true, %if.end433 ], [ %calltmp444, %lor.rhs442 ]
  br i1 %lor.val445, label %if.then446, label %if.end447

if.then446:                                       ; preds = %lor.end443
  %loadtmp448 = load i32, ptr %my, align 4
  %loadtmp449 = load i32, ptr %spd, align 4
  %add.ov.res450 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp448, i32 %loadtmp449)
  %add.val451 = extractvalue { i32, i1 } %add.ov.res450, 0
  %add.ov.flag452 = extractvalue { i32, i1 } %add.ov.res450, 1
  br i1 %add.ov.flag452, label %add.ov.fail453, label %add.ov.ok454

if.end447:                                        ; preds = %add.ov.ok454, %lor.end443
  %loadtmp455 = load i32, ptr %px, align 4
  %loadtmp456 = load i32, ptr %mx, align 4
  %add.ov.res457 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp455, i32 %loadtmp456)
  %add.val458 = extractvalue { i32, i1 } %add.ov.res457, 0
  %add.ov.flag459 = extractvalue { i32, i1 } %add.ov.res457, 1
  br i1 %add.ov.flag459, label %add.ov.fail460, label %add.ov.ok461

add.ov.fail453:                                   ; preds = %if.then446
  %45 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok454:                                     ; preds = %if.then446
  store i32 %add.val451, ptr %my, align 4
  br label %if.end447

add.ov.fail460:                                   ; preds = %if.end447
  %46 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok461:                                     ; preds = %if.end447
  %loadtmp462 = load i32, ptr %W, align 4
  %sub.ov.res463 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp462, i32 44)
  %sub.val464 = extractvalue { i32, i1 } %sub.ov.res463, 0
  %sub.ov.flag465 = extractvalue { i32, i1 } %sub.ov.res463, 1
  br i1 %sub.ov.flag465, label %sub.ov.fail466, label %sub.ov.ok467

sub.ov.fail466:                                   ; preds = %add.ov.ok461
  %47 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok467:                                     ; preds = %add.ov.ok461
  %calltmp468 = call i32 @clamp_i(i32 %add.val458, i32 12, i32 %sub.val464)
  store i32 %calltmp468, ptr %px, align 4
  %loadtmp469 = load i32, ptr %py, align 4
  %loadtmp470 = load i32, ptr %my, align 4
  %add.ov.res471 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp469, i32 %loadtmp470)
  %add.val472 = extractvalue { i32, i1 } %add.ov.res471, 0
  %add.ov.flag473 = extractvalue { i32, i1 } %add.ov.res471, 1
  br i1 %add.ov.flag473, label %add.ov.fail474, label %add.ov.ok475

add.ov.fail474:                                   ; preds = %sub.ov.ok467
  %48 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok475:                                     ; preds = %sub.ov.ok467
  %loadtmp476 = load i32, ptr %H, align 4
  %sub.ov.res477 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp476, i32 48)
  %sub.val478 = extractvalue { i32, i1 } %sub.ov.res477, 0
  %sub.ov.flag479 = extractvalue { i32, i1 } %sub.ov.res477, 1
  br i1 %sub.ov.flag479, label %sub.ov.fail480, label %sub.ov.ok481

sub.ov.fail480:                                   ; preds = %add.ov.ok475
  %49 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok481:                                     ; preds = %add.ov.ok475
  %calltmp482 = call i32 @clamp_i(i32 %add.val472, i32 68, i32 %sub.val478)
  store i32 %calltmp482, ptr %py, align 4
  %loadtmp483 = load i32, ptr %px, align 4
  %add.ov.res484 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp483, i32 16)
  %add.val485 = extractvalue { i32, i1 } %add.ov.res484, 0
  %add.ov.flag486 = extractvalue { i32, i1 } %add.ov.res484, 1
  br i1 %add.ov.flag486, label %add.ov.fail487, label %add.ov.ok488

add.ov.fail487:                                   ; preds = %sub.ov.ok481
  %50 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok488:                                     ; preds = %sub.ov.ok481
  store i32 %add.val485, ptr %pcx, align 4
  %loadtmp489 = load i32, ptr %py, align 4
  %add.ov.res490 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp489, i32 16)
  %add.val491 = extractvalue { i32, i1 } %add.ov.res490, 0
  %add.ov.flag492 = extractvalue { i32, i1 } %add.ov.res490, 1
  br i1 %add.ov.flag492, label %add.ov.fail493, label %add.ov.ok494

add.ov.fail493:                                   ; preds = %add.ov.ok488
  %51 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok494:                                     ; preds = %add.ov.ok488
  store i32 %add.val491, ptr %pcy, align 4
  %calltmp495 = call i32 @GetMouseX()
  %loadtmp496 = load i32, ptr %pcx, align 4
  %sub.ov.res497 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %calltmp495, i32 %loadtmp496)
  %sub.val498 = extractvalue { i32, i1 } %sub.ov.res497, 0
  %sub.ov.flag499 = extractvalue { i32, i1 } %sub.ov.res497, 1
  br i1 %sub.ov.flag499, label %sub.ov.fail500, label %sub.ov.ok501

sub.ov.fail500:                                   ; preds = %add.ov.ok494
  %52 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok501:                                     ; preds = %add.ov.ok494
  store i32 %sub.val498, ptr %mdx, align 4
  %calltmp502 = call i32 @GetMouseY()
  %loadtmp503 = load i32, ptr %pcy, align 4
  %sub.ov.res504 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %calltmp502, i32 %loadtmp503)
  %sub.val505 = extractvalue { i32, i1 } %sub.ov.res504, 0
  %sub.ov.flag506 = extractvalue { i32, i1 } %sub.ov.res504, 1
  br i1 %sub.ov.flag506, label %sub.ov.fail507, label %sub.ov.ok508

sub.ov.fail507:                                   ; preds = %sub.ov.ok501
  %53 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok508:                                     ; preds = %sub.ov.ok501
  store i32 %sub.val505, ptr %mdy, align 4
  %loadtmp509 = load i32, ptr %mdx, align 4
  %calltmp510 = call i32 @iabs(i32 %loadtmp509)
  %loadtmp511 = load i32, ptr %mdy, align 4
  %calltmp512 = call i32 @iabs(i32 %loadtmp511)
  %add.ov.res513 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %calltmp510, i32 %calltmp512)
  %add.val514 = extractvalue { i32, i1 } %add.ov.res513, 0
  %add.ov.flag515 = extractvalue { i32, i1 } %add.ov.res513, 1
  br i1 %add.ov.flag515, label %add.ov.fail516, label %add.ov.ok517

add.ov.fail516:                                   ; preds = %sub.ov.ok508
  %54 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok517:                                     ; preds = %sub.ov.ok508
  store i32 %add.val514, ptr %md, align 4
  %loadtmp518 = load i32, ptr %md, align 4
  %sgt519 = icmp sgt i32 %loadtmp518, 6
  br i1 %sgt519, label %if.then520, label %if.end521

if.then520:                                       ; preds = %add.ov.ok517
  %loadtmp522 = load i32, ptr %mdx, align 4
  %mul.ov.res = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp522, i32 13)
  %mul.val = extractvalue { i32, i1 } %mul.ov.res, 0
  %mul.ov.flag = extractvalue { i32, i1 } %mul.ov.res, 1
  br i1 %mul.ov.flag, label %mul.ov.fail, label %mul.ov.ok

if.end521:                                        ; preds = %if.end553, %add.ov.ok517
  %calltmp554 = call i1 @IsMouseButtonDown(i32 0)
  br i1 %calltmp554, label %lor.end556, label %lor.rhs555

mul.ov.fail:                                      ; preds = %if.then520
  %55 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok:                                        ; preds = %if.then520
  %loadtmp523 = load i32, ptr %md, align 4
  %div.iszero = icmp eq i32 %loadtmp523, 0
  %div.ismin524 = icmp eq i32 %mul.val, -2147483648
  %div.isneg1 = icmp eq i32 %loadtmp523, -1
  %div.ov525 = and i1 %div.ismin524, %div.isneg1
  %div.bad526 = or i1 %div.iszero, %div.ov525
  br i1 %div.bad526, label %div.fail527, label %div.ok528

div.fail527:                                      ; preds = %mul.ov.ok
  %56 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok528:                                        ; preds = %mul.ov.ok
  %sdiv529 = sdiv i32 %mul.val, %loadtmp523
  store i32 %sdiv529, ptr %aim_dx, align 4
  %loadtmp530 = load i32, ptr %mdy, align 4
  %mul.ov.res531 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp530, i32 13)
  %mul.val532 = extractvalue { i32, i1 } %mul.ov.res531, 0
  %mul.ov.flag533 = extractvalue { i32, i1 } %mul.ov.res531, 1
  br i1 %mul.ov.flag533, label %mul.ov.fail534, label %mul.ov.ok535

mul.ov.fail534:                                   ; preds = %div.ok528
  %57 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok535:                                     ; preds = %div.ok528
  %loadtmp536 = load i32, ptr %md, align 4
  %div.iszero537 = icmp eq i32 %loadtmp536, 0
  %div.ismin538 = icmp eq i32 %mul.val532, -2147483648
  %div.isneg1539 = icmp eq i32 %loadtmp536, -1
  %div.ov540 = and i1 %div.ismin538, %div.isneg1539
  %div.bad541 = or i1 %div.iszero537, %div.ov540
  br i1 %div.bad541, label %div.fail542, label %div.ok543

div.fail542:                                      ; preds = %mul.ov.ok535
  %58 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok543:                                        ; preds = %mul.ov.ok535
  %sdiv544 = sdiv i32 %mul.val532, %loadtmp536
  store i32 %sdiv544, ptr %aim_dy, align 4
  %loadtmp545 = load i32, ptr %aim_dx, align 4
  %eq546 = icmp eq i32 %loadtmp545, 0
  br i1 %eq546, label %land.rhs547, label %land.end548

land.rhs547:                                      ; preds = %div.ok543
  %loadtmp549 = load i32, ptr %aim_dy, align 4
  %eq550 = icmp eq i32 %loadtmp549, 0
  br label %land.end548

land.end548:                                      ; preds = %land.rhs547, %div.ok543
  %land.val551 = phi i1 [ false, %div.ok543 ], [ %eq550, %land.rhs547 ]
  br i1 %land.val551, label %if.then552, label %if.end553

if.then552:                                       ; preds = %land.end548
  store i32 -13, ptr %aim_dy, align 4
  br label %if.end553

if.end553:                                        ; preds = %if.then552, %land.end548
  br label %if.end521

lor.rhs555:                                       ; preds = %if.end521
  %calltmp557 = call i1 @IsKeyDown(i32 32)
  br label %lor.end556

lor.end556:                                       ; preds = %lor.rhs555, %if.end521
  %lor.val558 = phi i1 [ true, %if.end521 ], [ %calltmp557, %lor.rhs555 ]
  br i1 %lor.val558, label %land.rhs559, label %land.end560

land.rhs559:                                      ; preds = %lor.end556
  %loadtmp561 = load i32, ptr %reload, align 4
  %sle562 = icmp sle i32 %loadtmp561, 0
  br label %land.end560

land.end560:                                      ; preds = %land.rhs559, %lor.end556
  %land.val563 = phi i1 [ false, %lor.end556 ], [ %sle562, %land.rhs559 ]
  br i1 %land.val563, label %if.then564, label %if.end565

if.then564:                                       ; preds = %land.end560
  %loadtmp566 = load i32, ptr %pcx, align 4
  %loadtmp567 = load i32, ptr %aim_dx, align 4
  %add.ov.res568 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp566, i32 %loadtmp567)
  %add.val569 = extractvalue { i32, i1 } %add.ov.res568, 0
  %add.ov.flag570 = extractvalue { i32, i1 } %add.ov.res568, 1
  br i1 %add.ov.flag570, label %add.ov.fail571, label %add.ov.ok572

if.end565:                                        ; preds = %if.end587, %land.end560
  %loadtmp670 = load i32, ptr %kills, align 4
  %div.ismin671 = icmp eq i32 %loadtmp670, -2147483648
  %div.ov672 = and i1 %div.ismin671, false
  %div.bad673 = or i1 false, %div.ov672
  br i1 %div.bad673, label %div.fail674, label %div.ok675

add.ov.fail571:                                   ; preds = %if.then564
  %59 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok572:                                     ; preds = %if.then564
  %loadtmp573 = load i32, ptr %pcy, align 4
  %loadtmp574 = load i32, ptr %aim_dy, align 4
  %add.ov.res575 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp573, i32 %loadtmp574)
  %add.val576 = extractvalue { i32, i1 } %add.ov.res575, 0
  %add.ov.flag577 = extractvalue { i32, i1 } %add.ov.res575, 1
  br i1 %add.ov.flag577, label %add.ov.fail578, label %add.ov.ok579

add.ov.fail578:                                   ; preds = %add.ov.ok572
  %60 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok579:                                     ; preds = %add.ov.ok572
  %loadtmp580 = load i32, ptr %aim_dx, align 4
  %loadtmp581 = load i32, ptr %aim_dy, align 4
  %loadtmp582 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %add.val569, i32 %add.val576, i32 %loadtmp580, i32 %loadtmp581, i32 0, i32 %loadtmp582)
  %loadtmp583 = load i32, ptr %triple, align 4
  %sgt584 = icmp sgt i32 %loadtmp583, 0
  br i1 %sgt584, label %if.then585, label %if.else586

if.then585:                                       ; preds = %add.ov.ok579
  %loadtmp588 = load i32, ptr %pcx, align 4
  %loadtmp589 = load i32, ptr %aim_dx, align 4
  %add.ov.res590 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp588, i32 %loadtmp589)
  %add.val591 = extractvalue { i32, i1 } %add.ov.res590, 0
  %add.ov.flag592 = extractvalue { i32, i1 } %add.ov.res590, 1
  br i1 %add.ov.flag592, label %add.ov.fail593, label %add.ov.ok594

if.else586:                                       ; preds = %add.ov.ok579
  store i32 8, ptr %reload, align 4
  br label %if.end587

if.end587:                                        ; preds = %if.else586, %sub.ov.ok668
  br label %if.end565

add.ov.fail593:                                   ; preds = %if.then585
  %61 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok594:                                     ; preds = %if.then585
  %loadtmp595 = load i32, ptr %pcy, align 4
  %loadtmp596 = load i32, ptr %aim_dy, align 4
  %add.ov.res597 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp595, i32 %loadtmp596)
  %add.val598 = extractvalue { i32, i1 } %add.ov.res597, 0
  %add.ov.flag599 = extractvalue { i32, i1 } %add.ov.res597, 1
  br i1 %add.ov.flag599, label %add.ov.fail600, label %add.ov.ok601

add.ov.fail600:                                   ; preds = %add.ov.ok594
  %62 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok601:                                     ; preds = %add.ov.ok594
  %loadtmp602 = load i32, ptr %aim_dx, align 4
  %loadtmp603 = load i32, ptr %aim_dy, align 4
  %div.ismin604 = icmp eq i32 %loadtmp603, -2147483648
  %div.ov605 = and i1 %div.ismin604, false
  %div.bad606 = or i1 false, %div.ov605
  br i1 %div.bad606, label %div.fail607, label %div.ok608

div.fail607:                                      ; preds = %add.ov.ok601
  %63 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok608:                                        ; preds = %add.ov.ok601
  %sdiv609 = sdiv i32 %loadtmp603, 3
  %sub.ov.res610 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp602, i32 %sdiv609)
  %sub.val611 = extractvalue { i32, i1 } %sub.ov.res610, 0
  %sub.ov.flag612 = extractvalue { i32, i1 } %sub.ov.res610, 1
  br i1 %sub.ov.flag612, label %sub.ov.fail613, label %sub.ov.ok614

sub.ov.fail613:                                   ; preds = %div.ok608
  %64 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok614:                                     ; preds = %div.ok608
  %loadtmp615 = load i32, ptr %aim_dy, align 4
  %loadtmp616 = load i32, ptr %aim_dx, align 4
  %div.ismin617 = icmp eq i32 %loadtmp616, -2147483648
  %div.ov618 = and i1 %div.ismin617, false
  %div.bad619 = or i1 false, %div.ov618
  br i1 %div.bad619, label %div.fail620, label %div.ok621

div.fail620:                                      ; preds = %sub.ov.ok614
  %65 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok621:                                        ; preds = %sub.ov.ok614
  %sdiv622 = sdiv i32 %loadtmp616, 3
  %add.ov.res623 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp615, i32 %sdiv622)
  %add.val624 = extractvalue { i32, i1 } %add.ov.res623, 0
  %add.ov.flag625 = extractvalue { i32, i1 } %add.ov.res623, 1
  br i1 %add.ov.flag625, label %add.ov.fail626, label %add.ov.ok627

add.ov.fail626:                                   ; preds = %div.ok621
  %66 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok627:                                     ; preds = %div.ok621
  %loadtmp628 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %add.val591, i32 %add.val598, i32 %sub.val611, i32 %add.val624, i32 0, i32 %loadtmp628)
  %loadtmp629 = load i32, ptr %pcx, align 4
  %loadtmp630 = load i32, ptr %aim_dx, align 4
  %add.ov.res631 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp629, i32 %loadtmp630)
  %add.val632 = extractvalue { i32, i1 } %add.ov.res631, 0
  %add.ov.flag633 = extractvalue { i32, i1 } %add.ov.res631, 1
  br i1 %add.ov.flag633, label %add.ov.fail634, label %add.ov.ok635

add.ov.fail634:                                   ; preds = %add.ov.ok627
  %67 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok635:                                     ; preds = %add.ov.ok627
  %loadtmp636 = load i32, ptr %pcy, align 4
  %loadtmp637 = load i32, ptr %aim_dy, align 4
  %add.ov.res638 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp636, i32 %loadtmp637)
  %add.val639 = extractvalue { i32, i1 } %add.ov.res638, 0
  %add.ov.flag640 = extractvalue { i32, i1 } %add.ov.res638, 1
  br i1 %add.ov.flag640, label %add.ov.fail641, label %add.ov.ok642

add.ov.fail641:                                   ; preds = %add.ov.ok635
  %68 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok642:                                     ; preds = %add.ov.ok635
  %loadtmp643 = load i32, ptr %aim_dx, align 4
  %loadtmp644 = load i32, ptr %aim_dy, align 4
  %div.ismin645 = icmp eq i32 %loadtmp644, -2147483648
  %div.ov646 = and i1 %div.ismin645, false
  %div.bad647 = or i1 false, %div.ov646
  br i1 %div.bad647, label %div.fail648, label %div.ok649

div.fail648:                                      ; preds = %add.ov.ok642
  %69 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok649:                                        ; preds = %add.ov.ok642
  %sdiv650 = sdiv i32 %loadtmp644, 3
  %add.ov.res651 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp643, i32 %sdiv650)
  %add.val652 = extractvalue { i32, i1 } %add.ov.res651, 0
  %add.ov.flag653 = extractvalue { i32, i1 } %add.ov.res651, 1
  br i1 %add.ov.flag653, label %add.ov.fail654, label %add.ov.ok655

add.ov.fail654:                                   ; preds = %div.ok649
  %70 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok655:                                     ; preds = %div.ok649
  %loadtmp656 = load i32, ptr %aim_dy, align 4
  %loadtmp657 = load i32, ptr %aim_dx, align 4
  %div.ismin658 = icmp eq i32 %loadtmp657, -2147483648
  %div.ov659 = and i1 %div.ismin658, false
  %div.bad660 = or i1 false, %div.ov659
  br i1 %div.bad660, label %div.fail661, label %div.ok662

div.fail661:                                      ; preds = %add.ov.ok655
  %71 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok662:                                        ; preds = %add.ov.ok655
  %sdiv663 = sdiv i32 %loadtmp657, 3
  %sub.ov.res664 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp656, i32 %sdiv663)
  %sub.val665 = extractvalue { i32, i1 } %sub.ov.res664, 0
  %sub.ov.flag666 = extractvalue { i32, i1 } %sub.ov.res664, 1
  br i1 %sub.ov.flag666, label %sub.ov.fail667, label %sub.ov.ok668

sub.ov.fail667:                                   ; preds = %div.ok662
  %72 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok668:                                     ; preds = %div.ok662
  %loadtmp669 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %add.val632, i32 %add.val639, i32 %add.val652, i32 %sub.val665, i32 0, i32 %loadtmp669)
  store i32 6, ptr %reload, align 4
  br label %if.end587

div.fail674:                                      ; preds = %if.end565
  %73 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok675:                                        ; preds = %if.end565
  %sdiv676 = sdiv i32 %loadtmp670, 6
  %add.ov.res677 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 1, i32 %sdiv676)
  %add.val678 = extractvalue { i32, i1 } %add.ov.res677, 0
  %add.ov.flag679 = extractvalue { i32, i1 } %add.ov.res677, 1
  br i1 %add.ov.flag679, label %add.ov.fail680, label %add.ov.ok681

add.ov.fail680:                                   ; preds = %div.ok675
  %74 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok681:                                     ; preds = %div.ok675
  store i32 %add.val678, ptr %wave, align 4
  %loadtmp682 = load i32, ptr %boss_hp, align 4
  %sle683 = icmp sle i32 %loadtmp682, 0
  br i1 %sle683, label %land.rhs684, label %land.end685

land.rhs684:                                      ; preds = %add.ov.ok681
  %loadtmp686 = load i32, ptr %wave, align 4
  %loadtmp687 = load i32, ptr %next_boss_wave, align 4
  %sge = icmp sge i32 %loadtmp686, %loadtmp687
  br label %land.end685

land.end685:                                      ; preds = %land.rhs684, %add.ov.ok681
  %land.val688 = phi i1 [ false, %add.ov.ok681 ], [ %sge, %land.rhs684 ]
  br i1 %land.val688, label %if.then689, label %if.end690

if.then689:                                       ; preds = %land.end685
  %loadtmp691 = load i32, ptr %wave, align 4
  %mul.ov.res692 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp691, i32 15)
  %mul.val693 = extractvalue { i32, i1 } %mul.ov.res692, 0
  %mul.ov.flag694 = extractvalue { i32, i1 } %mul.ov.res692, 1
  br i1 %mul.ov.flag694, label %mul.ov.fail695, label %mul.ov.ok696

if.end690:                                        ; preds = %add.ov.ok720, %land.end685
  %loadtmp721 = load i32, ptr %spawn_t, align 4
  %sub.ov.res722 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp721, i32 1)
  %sub.val723 = extractvalue { i32, i1 } %sub.ov.res722, 0
  %sub.ov.flag724 = extractvalue { i32, i1 } %sub.ov.res722, 1
  br i1 %sub.ov.flag724, label %sub.ov.fail725, label %sub.ov.ok726

mul.ov.fail695:                                   ; preds = %if.then689
  %75 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok696:                                     ; preds = %if.then689
  %add.ov.res697 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 45, i32 %mul.val693)
  %add.val698 = extractvalue { i32, i1 } %add.ov.res697, 0
  %add.ov.flag699 = extractvalue { i32, i1 } %add.ov.res697, 1
  br i1 %add.ov.flag699, label %add.ov.fail700, label %add.ov.ok701

add.ov.fail700:                                   ; preds = %mul.ov.ok696
  %76 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok701:                                     ; preds = %mul.ov.ok696
  store i32 %add.val698, ptr %boss_max, align 4
  %loadtmp702 = load i32, ptr %boss_max, align 4
  store i32 %loadtmp702, ptr %boss_hp, align 4
  %loadtmp703 = load i32, ptr %W, align 4
  %div.ismin704 = icmp eq i32 %loadtmp703, -2147483648
  %div.ov705 = and i1 %div.ismin704, false
  %div.bad706 = or i1 false, %div.ov705
  br i1 %div.bad706, label %div.fail707, label %div.ok708

div.fail707:                                      ; preds = %add.ov.ok701
  %77 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok708:                                        ; preds = %add.ov.ok701
  %sdiv709 = sdiv i32 %loadtmp703, 2
  %sub.ov.res710 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %sdiv709, i32 50)
  %sub.val711 = extractvalue { i32, i1 } %sub.ov.res710, 0
  %sub.ov.flag712 = extractvalue { i32, i1 } %sub.ov.res710, 1
  br i1 %sub.ov.flag712, label %sub.ov.fail713, label %sub.ov.ok714

sub.ov.fail713:                                   ; preds = %div.ok708
  %78 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok714:                                     ; preds = %div.ok708
  store i32 %sub.val711, ptr %boss_x, align 4
  store i32 95, ptr %boss_y, align 4
  store i32 35, ptr %boss_cd, align 4
  %loadtmp715 = load i32, ptr %wave, align 4
  %add.ov.res716 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp715, i32 3)
  %add.val717 = extractvalue { i32, i1 } %add.ov.res716, 0
  %add.ov.flag718 = extractvalue { i32, i1 } %add.ov.res716, 1
  br i1 %add.ov.flag718, label %add.ov.fail719, label %add.ov.ok720

add.ov.fail719:                                   ; preds = %sub.ov.ok714
  %79 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok720:                                     ; preds = %sub.ov.ok714
  store i32 %add.val717, ptr %next_boss_wave, align 4
  store i32 14, ptr %shake, align 4
  store i32 8, ptr %flash, align 4
  br label %if.end690

sub.ov.fail725:                                   ; preds = %if.end690
  %80 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok726:                                     ; preds = %if.end690
  store i32 %sub.val723, ptr %spawn_t, align 4
  %loadtmp727 = load i32, ptr %spawn_t, align 4
  %sle728 = icmp sle i32 %loadtmp727, 0
  br i1 %sle728, label %if.then729, label %if.end730

if.then729:                                       ; preds = %sub.ov.ok726
  %loadtmp731 = load i32, ptr %W, align 4
  %loadtmp732 = load i32, ptr %H, align 4
  %loadtmp733 = load i32, ptr %wave, align 4
  %loadtmp734 = load i32, ptr %MAX_E, align 4
  call void @spawn_enemy(ptr %ex, ptr %ey, ptr %ehp, ptr %emaxhp, ptr %ecd, ptr %etype, i32 %loadtmp731, i32 %loadtmp732, i32 %loadtmp733, i32 %loadtmp734)
  %loadtmp735 = load i32, ptr %wave, align 4
  %mul.ov.res736 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp735, i32 7)
  %mul.val737 = extractvalue { i32, i1 } %mul.ov.res736, 0
  %mul.ov.flag738 = extractvalue { i32, i1 } %mul.ov.res736, 1
  br i1 %mul.ov.flag738, label %mul.ov.fail739, label %mul.ov.ok740

if.end730:                                        ; preds = %sub.ov.ok745, %sub.ov.ok726
  %loadtmp747 = load i32, ptr %boss_hp, align 4
  %sgt748 = icmp sgt i32 %loadtmp747, 0
  br i1 %sgt748, label %if.then749, label %if.end750

mul.ov.fail739:                                   ; preds = %if.then729
  %81 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok740:                                     ; preds = %if.then729
  %sub.ov.res741 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 115, i32 %mul.val737)
  %sub.val742 = extractvalue { i32, i1 } %sub.ov.res741, 0
  %sub.ov.flag743 = extractvalue { i32, i1 } %sub.ov.res741, 1
  br i1 %sub.ov.flag743, label %sub.ov.fail744, label %sub.ov.ok745

sub.ov.fail744:                                   ; preds = %mul.ov.ok740
  %82 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok745:                                     ; preds = %mul.ov.ok740
  %calltmp746 = call i32 @clamp_i(i32 %sub.val742, i32 30, i32 115)
  store i32 %calltmp746, ptr %spawn_t, align 4
  br label %if.end730

if.then749:                                       ; preds = %if.end730
  %loadtmp751 = load i32, ptr %boss_x, align 4
  %loadtmp752 = load i32, ptr %boss_dir, align 4
  %add.ov.res753 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp751, i32 %loadtmp752)
  %add.val754 = extractvalue { i32, i1 } %add.ov.res753, 0
  %add.ov.flag755 = extractvalue { i32, i1 } %add.ov.res753, 1
  br i1 %add.ov.flag755, label %add.ov.fail756, label %add.ov.ok757

if.end750:                                        ; preds = %if.end788, %if.end730
  store i32 0, ptr %ei, align 4
  br label %while.cond828

add.ov.fail756:                                   ; preds = %if.then749
  %83 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok757:                                     ; preds = %if.then749
  store i32 %add.val754, ptr %boss_x, align 4
  %loadtmp758 = load i32, ptr %boss_x, align 4
  %slt759 = icmp slt i32 %loadtmp758, 60
  br i1 %slt759, label %lor.end761, label %lor.rhs760

lor.rhs760:                                       ; preds = %add.ov.ok757
  %loadtmp762 = load i32, ptr %boss_x, align 4
  %loadtmp763 = load i32, ptr %W, align 4
  %sub.ov.res764 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp763, i32 160)
  %sub.val765 = extractvalue { i32, i1 } %sub.ov.res764, 0
  %sub.ov.flag766 = extractvalue { i32, i1 } %sub.ov.res764, 1
  br i1 %sub.ov.flag766, label %sub.ov.fail767, label %sub.ov.ok768

lor.end761:                                       ; preds = %sub.ov.ok768, %add.ov.ok757
  %lor.val770 = phi i1 [ true, %add.ov.ok757 ], [ %sgt769, %sub.ov.ok768 ]
  br i1 %lor.val770, label %if.then771, label %if.end772

sub.ov.fail767:                                   ; preds = %lor.rhs760
  %84 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok768:                                     ; preds = %lor.rhs760
  %sgt769 = icmp sgt i32 %loadtmp762, %sub.val765
  br label %lor.end761

if.then771:                                       ; preds = %lor.end761
  %loadtmp773 = load i32, ptr %boss_dir, align 4
  %sub.ov.res774 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 0, i32 %loadtmp773)
  %sub.val775 = extractvalue { i32, i1 } %sub.ov.res774, 0
  %sub.ov.flag776 = extractvalue { i32, i1 } %sub.ov.res774, 1
  br i1 %sub.ov.flag776, label %sub.ov.fail777, label %sub.ov.ok778

if.end772:                                        ; preds = %sub.ov.ok778, %lor.end761
  %loadtmp779 = load i32, ptr %boss_cd, align 4
  %sub.ov.res780 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp779, i32 1)
  %sub.val781 = extractvalue { i32, i1 } %sub.ov.res780, 0
  %sub.ov.flag782 = extractvalue { i32, i1 } %sub.ov.res780, 1
  br i1 %sub.ov.flag782, label %sub.ov.fail783, label %sub.ov.ok784

sub.ov.fail777:                                   ; preds = %if.then771
  %85 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok778:                                     ; preds = %if.then771
  store i32 %sub.val775, ptr %boss_dir, align 4
  br label %if.end772

sub.ov.fail783:                                   ; preds = %if.end772
  %86 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok784:                                     ; preds = %if.end772
  store i32 %sub.val781, ptr %boss_cd, align 4
  %loadtmp785 = load i32, ptr %boss_cd, align 4
  %sle786 = icmp sle i32 %loadtmp785, 0
  br i1 %sle786, label %if.then787, label %if.end788

if.then787:                                       ; preds = %sub.ov.ok784
  %loadtmp789 = load i32, ptr %boss_x, align 4
  %add.ov.res790 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp789, i32 50)
  %add.val791 = extractvalue { i32, i1 } %add.ov.res790, 0
  %add.ov.flag792 = extractvalue { i32, i1 } %add.ov.res790, 1
  br i1 %add.ov.flag792, label %add.ov.fail793, label %add.ov.ok794

if.end788:                                        ; preds = %sub.ov.ok826, %sub.ov.ok784
  br label %if.end750

add.ov.fail793:                                   ; preds = %if.then787
  %87 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok794:                                     ; preds = %if.then787
  store i32 %add.val791, ptr %bcx, align 4
  %loadtmp795 = load i32, ptr %boss_y, align 4
  %add.ov.res796 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp795, i32 50)
  %add.val797 = extractvalue { i32, i1 } %add.ov.res796, 0
  %add.ov.flag798 = extractvalue { i32, i1 } %add.ov.res796, 1
  br i1 %add.ov.flag798, label %add.ov.fail799, label %add.ov.ok800

add.ov.fail799:                                   ; preds = %add.ov.ok794
  %88 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok800:                                     ; preds = %add.ov.ok794
  store i32 %add.val797, ptr %bcy, align 4
  %loadtmp801 = load i32, ptr %bcx, align 4
  %loadtmp802 = load i32, ptr %bcy, align 4
  %loadtmp803 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %loadtmp801, i32 %loadtmp802, i32 0, i32 6, i32 1, i32 %loadtmp803)
  %loadtmp804 = load i32, ptr %bcx, align 4
  %loadtmp805 = load i32, ptr %bcy, align 4
  %loadtmp806 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %loadtmp804, i32 %loadtmp805, i32 -5, i32 5, i32 1, i32 %loadtmp806)
  %loadtmp807 = load i32, ptr %bcx, align 4
  %loadtmp808 = load i32, ptr %bcy, align 4
  %loadtmp809 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %loadtmp807, i32 %loadtmp808, i32 5, i32 5, i32 1, i32 %loadtmp809)
  %loadtmp810 = load i32, ptr %bcx, align 4
  %loadtmp811 = load i32, ptr %bcy, align 4
  %loadtmp812 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %loadtmp810, i32 %loadtmp811, i32 -7, i32 2, i32 1, i32 %loadtmp812)
  %loadtmp813 = load i32, ptr %bcx, align 4
  %loadtmp814 = load i32, ptr %bcy, align 4
  %loadtmp815 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %loadtmp813, i32 %loadtmp814, i32 7, i32 2, i32 1, i32 %loadtmp815)
  %loadtmp816 = load i32, ptr %wave, align 4
  %mul.ov.res817 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp816, i32 2)
  %mul.val818 = extractvalue { i32, i1 } %mul.ov.res817, 0
  %mul.ov.flag819 = extractvalue { i32, i1 } %mul.ov.res817, 1
  br i1 %mul.ov.flag819, label %mul.ov.fail820, label %mul.ov.ok821

mul.ov.fail820:                                   ; preds = %add.ov.ok800
  %89 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok821:                                     ; preds = %add.ov.ok800
  %sub.ov.res822 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 60, i32 %mul.val818)
  %sub.val823 = extractvalue { i32, i1 } %sub.ov.res822, 0
  %sub.ov.flag824 = extractvalue { i32, i1 } %sub.ov.res822, 1
  br i1 %sub.ov.flag824, label %sub.ov.fail825, label %sub.ov.ok826

sub.ov.fail825:                                   ; preds = %mul.ov.ok821
  %90 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok826:                                     ; preds = %mul.ov.ok821
  %calltmp827 = call i32 @clamp_i(i32 %sub.val823, i32 26, i32 60)
  store i32 %calltmp827, ptr %boss_cd, align 4
  br label %if.end788

while.cond828:                                    ; preds = %add.ov.ok1226, %if.end750
  %loadtmp831 = load i32, ptr %ei, align 4
  %loadtmp832 = load i32, ptr %MAX_E, align 4
  %slt833 = icmp slt i32 %loadtmp831, %loadtmp832
  br i1 %slt833, label %while.body829, label %while.exit830

while.body829:                                    ; preds = %while.cond828
  %loadtmp834 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp835 = load i32, ptr %ei, align 4
  %sext836 = sext i32 %loadtmp835 to i64
  store { ptr, i64, i64 } %loadtmp834, ptr %list.tmp837, align 8
  %list.idx.len.ptr838 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp837, i32 0, i32 1
  %list.idx.len839 = load i64, ptr %list.idx.len.ptr838, align 8
  %list.idx.neg840 = icmp slt i64 %sext836, 0
  %list.idx.oob841 = icmp sge i64 %sext836, %list.idx.len839
  %list.idx.bad842 = or i1 %list.idx.neg840, %list.idx.oob841
  br i1 %list.idx.bad842, label %list.idx.fail843, label %list.idx.ok844

while.exit830:                                    ; preds = %while.cond828
  store i32 0, ptr %bi, align 4
  br label %while.cond1227

list.idx.fail843:                                 ; preds = %while.body829
  %91 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok844:                                   ; preds = %while.body829
  %list.data.ptr845 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp837, i32 0, i32 0
  %list.data846 = load ptr, ptr %list.data.ptr845, align 8
  %list.elem.ptr847 = getelementptr i32, ptr %list.data846, i64 %sext836
  %loadtmp848 = load i32, ptr %list.elem.ptr847, align 4
  %sgt849 = icmp sgt i32 %loadtmp848, 0
  br i1 %sgt849, label %if.then850, label %if.end851

if.then850:                                       ; preds = %list.idx.ok844
  %loadtmp852 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp853 = load i32, ptr %ei, align 4
  %sext854 = sext i32 %loadtmp853 to i64
  store { ptr, i64, i64 } %loadtmp852, ptr %list.tmp855, align 8
  %list.idx.len.ptr856 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp855, i32 0, i32 1
  %list.idx.len857 = load i64, ptr %list.idx.len.ptr856, align 8
  %list.idx.neg858 = icmp slt i64 %sext854, 0
  %list.idx.oob859 = icmp sge i64 %sext854, %list.idx.len857
  %list.idx.bad860 = or i1 %list.idx.neg858, %list.idx.oob859
  br i1 %list.idx.bad860, label %list.idx.fail861, label %list.idx.ok862

if.end851:                                        ; preds = %if.end1214, %list.idx.ok844
  %loadtmp1221 = load i32, ptr %ei, align 4
  %add.ov.res1222 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1221, i32 1)
  %add.val1223 = extractvalue { i32, i1 } %add.ov.res1222, 0
  %add.ov.flag1224 = extractvalue { i32, i1 } %add.ov.res1222, 1
  br i1 %add.ov.flag1224, label %add.ov.fail1225, label %add.ov.ok1226

list.idx.fail861:                                 ; preds = %if.then850
  %92 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok862:                                   ; preds = %if.then850
  %list.data.ptr863 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp855, i32 0, i32 0
  %list.data864 = load ptr, ptr %list.data.ptr863, align 8
  %list.elem.ptr865 = getelementptr i32, ptr %list.data864, i64 %sext854
  %loadtmp866 = load i32, ptr %list.elem.ptr865, align 4
  %add.ov.res867 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp866, i32 16)
  %add.val868 = extractvalue { i32, i1 } %add.ov.res867, 0
  %add.ov.flag869 = extractvalue { i32, i1 } %add.ov.res867, 1
  br i1 %add.ov.flag869, label %add.ov.fail870, label %add.ov.ok871

add.ov.fail870:                                   ; preds = %list.idx.ok862
  %93 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok871:                                     ; preds = %list.idx.ok862
  store i32 %add.val868, ptr %ecx, align 4
  %loadtmp872 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp873 = load i32, ptr %ei, align 4
  %sext874 = sext i32 %loadtmp873 to i64
  store { ptr, i64, i64 } %loadtmp872, ptr %list.tmp875, align 8
  %list.idx.len.ptr876 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp875, i32 0, i32 1
  %list.idx.len877 = load i64, ptr %list.idx.len.ptr876, align 8
  %list.idx.neg878 = icmp slt i64 %sext874, 0
  %list.idx.oob879 = icmp sge i64 %sext874, %list.idx.len877
  %list.idx.bad880 = or i1 %list.idx.neg878, %list.idx.oob879
  br i1 %list.idx.bad880, label %list.idx.fail881, label %list.idx.ok882

list.idx.fail881:                                 ; preds = %add.ov.ok871
  %94 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok882:                                   ; preds = %add.ov.ok871
  %list.data.ptr883 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp875, i32 0, i32 0
  %list.data884 = load ptr, ptr %list.data.ptr883, align 8
  %list.elem.ptr885 = getelementptr i32, ptr %list.data884, i64 %sext874
  %loadtmp886 = load i32, ptr %list.elem.ptr885, align 4
  %add.ov.res887 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp886, i32 16)
  %add.val888 = extractvalue { i32, i1 } %add.ov.res887, 0
  %add.ov.flag889 = extractvalue { i32, i1 } %add.ov.res887, 1
  br i1 %add.ov.flag889, label %add.ov.fail890, label %add.ov.ok891

add.ov.fail890:                                   ; preds = %list.idx.ok882
  %95 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok891:                                     ; preds = %list.idx.ok882
  store i32 %add.val888, ptr %ecy, align 4
  %loadtmp892 = load i32, ptr %pcx, align 4
  %loadtmp893 = load i32, ptr %ecx, align 4
  %sub.ov.res894 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp892, i32 %loadtmp893)
  %sub.val895 = extractvalue { i32, i1 } %sub.ov.res894, 0
  %sub.ov.flag896 = extractvalue { i32, i1 } %sub.ov.res894, 1
  br i1 %sub.ov.flag896, label %sub.ov.fail897, label %sub.ov.ok898

sub.ov.fail897:                                   ; preds = %add.ov.ok891
  %96 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok898:                                     ; preds = %add.ov.ok891
  store i32 %sub.val895, ptr %dx, align 4
  %loadtmp899 = load i32, ptr %pcy, align 4
  %loadtmp900 = load i32, ptr %ecy, align 4
  %sub.ov.res901 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp899, i32 %loadtmp900)
  %sub.val902 = extractvalue { i32, i1 } %sub.ov.res901, 0
  %sub.ov.flag903 = extractvalue { i32, i1 } %sub.ov.res901, 1
  br i1 %sub.ov.flag903, label %sub.ov.fail904, label %sub.ov.ok905

sub.ov.fail904:                                   ; preds = %sub.ov.ok898
  %97 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok905:                                     ; preds = %sub.ov.ok898
  store i32 %sub.val902, ptr %dy, align 4
  %loadtmp906 = load i32, ptr %dx, align 4
  %calltmp907 = call i32 @iabs(i32 %loadtmp906)
  %loadtmp908 = load i32, ptr %dy, align 4
  %calltmp909 = call i32 @iabs(i32 %loadtmp908)
  %add.ov.res910 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %calltmp907, i32 %calltmp909)
  %add.val911 = extractvalue { i32, i1 } %add.ov.res910, 0
  %add.ov.flag912 = extractvalue { i32, i1 } %add.ov.res910, 1
  br i1 %add.ov.flag912, label %add.ov.fail913, label %add.ov.ok914

add.ov.fail913:                                   ; preds = %sub.ov.ok905
  %98 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok914:                                     ; preds = %sub.ov.ok905
  store i32 %add.val911, ptr %d, align 4
  %loadtmp915 = load { ptr, i64, i64 }, ptr %etype, align 8
  %loadtmp916 = load i32, ptr %ei, align 4
  %sext917 = sext i32 %loadtmp916 to i64
  store { ptr, i64, i64 } %loadtmp915, ptr %list.tmp918, align 8
  %list.idx.len.ptr919 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp918, i32 0, i32 1
  %list.idx.len920 = load i64, ptr %list.idx.len.ptr919, align 8
  %list.idx.neg921 = icmp slt i64 %sext917, 0
  %list.idx.oob922 = icmp sge i64 %sext917, %list.idx.len920
  %list.idx.bad923 = or i1 %list.idx.neg921, %list.idx.oob922
  br i1 %list.idx.bad923, label %list.idx.fail924, label %list.idx.ok925

list.idx.fail924:                                 ; preds = %add.ov.ok914
  %99 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok925:                                   ; preds = %add.ov.ok914
  %list.data.ptr926 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp918, i32 0, i32 0
  %list.data927 = load ptr, ptr %list.data.ptr926, align 8
  %list.elem.ptr928 = getelementptr i32, ptr %list.data927, i64 %sext917
  %loadtmp929 = load i32, ptr %list.elem.ptr928, align 4
  %div.ismin930 = icmp eq i32 %loadtmp929, -2147483648
  %div.ov931 = and i1 %div.ismin930, false
  %div.bad932 = or i1 false, %div.ov931
  br i1 %div.bad932, label %div.fail933, label %div.ok934

div.fail933:                                      ; preds = %list.idx.ok925
  %100 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok934:                                        ; preds = %list.idx.ok925
  %sdiv935 = sdiv i32 %loadtmp929, 2
  %sub.ov.res936 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 3, i32 %sdiv935)
  %sub.val937 = extractvalue { i32, i1 } %sub.ov.res936, 0
  %sub.ov.flag938 = extractvalue { i32, i1 } %sub.ov.res936, 1
  br i1 %sub.ov.flag938, label %sub.ov.fail939, label %sub.ov.ok940

sub.ov.fail939:                                   ; preds = %div.ok934
  %101 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok940:                                     ; preds = %div.ok934
  store i32 %sub.val937, ptr %espd, align 4
  %loadtmp941 = load i32, ptr %d, align 4
  %sgt942 = icmp sgt i32 %loadtmp941, 110
  br i1 %sgt942, label %if.then943, label %if.end944

if.then943:                                       ; preds = %sub.ov.ok940
  %loadtmp945 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp946 = load i32, ptr %ei, align 4
  %sext947 = sext i32 %loadtmp946 to i64
  store { ptr, i64, i64 } %loadtmp945, ptr %list.addr.tmp948, align 8
  %list.addr.len.ptr949 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp948, i32 0, i32 1
  %list.addr.len950 = load i64, ptr %list.addr.len.ptr949, align 8
  %list.addr.neg951 = icmp slt i64 %sext947, 0
  %list.addr.oob952 = icmp sge i64 %sext947, %list.addr.len950
  %list.addr.bad953 = or i1 %list.addr.neg951, %list.addr.oob952
  br i1 %list.addr.bad953, label %list.addr.fail954, label %list.addr.ok955

if.end944:                                        ; preds = %sub.ov.ok1057, %sub.ov.ok940
  %loadtmp1059 = load { ptr, i64, i64 }, ptr %ecd, align 8
  %loadtmp1060 = load i32, ptr %ei, align 4
  %sext1061 = sext i32 %loadtmp1060 to i64
  store { ptr, i64, i64 } %loadtmp1059, ptr %list.addr.tmp1062, align 8
  %list.addr.len.ptr1063 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1062, i32 0, i32 1
  %list.addr.len1064 = load i64, ptr %list.addr.len.ptr1063, align 8
  %list.addr.neg1065 = icmp slt i64 %sext1061, 0
  %list.addr.oob1066 = icmp sge i64 %sext1061, %list.addr.len1064
  %list.addr.bad1067 = or i1 %list.addr.neg1065, %list.addr.oob1066
  br i1 %list.addr.bad1067, label %list.addr.fail1068, label %list.addr.ok1069

list.addr.fail954:                                ; preds = %if.then943
  %102 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok955:                                  ; preds = %if.then943
  %list.data.ptr956 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp948, i32 0, i32 0
  %list.data957 = load ptr, ptr %list.data.ptr956, align 8
  %list.elem.ptr958 = getelementptr i32, ptr %list.data957, i64 %sext947
  %loadtmp959 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp960 = load i32, ptr %ei, align 4
  %sext961 = sext i32 %loadtmp960 to i64
  store { ptr, i64, i64 } %loadtmp959, ptr %list.tmp962, align 8
  %list.idx.len.ptr963 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp962, i32 0, i32 1
  %list.idx.len964 = load i64, ptr %list.idx.len.ptr963, align 8
  %list.idx.neg965 = icmp slt i64 %sext961, 0
  %list.idx.oob966 = icmp sge i64 %sext961, %list.idx.len964
  %list.idx.bad967 = or i1 %list.idx.neg965, %list.idx.oob966
  br i1 %list.idx.bad967, label %list.idx.fail968, label %list.idx.ok969

list.idx.fail968:                                 ; preds = %list.addr.ok955
  %103 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok969:                                   ; preds = %list.addr.ok955
  %list.data.ptr970 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp962, i32 0, i32 0
  %list.data971 = load ptr, ptr %list.data.ptr970, align 8
  %list.elem.ptr972 = getelementptr i32, ptr %list.data971, i64 %sext961
  %loadtmp973 = load i32, ptr %list.elem.ptr972, align 4
  %loadtmp974 = load i32, ptr %dx, align 4
  %loadtmp975 = load i32, ptr %espd, align 4
  %mul.ov.res976 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp974, i32 %loadtmp975)
  %mul.val977 = extractvalue { i32, i1 } %mul.ov.res976, 0
  %mul.ov.flag978 = extractvalue { i32, i1 } %mul.ov.res976, 1
  br i1 %mul.ov.flag978, label %mul.ov.fail979, label %mul.ov.ok980

mul.ov.fail979:                                   ; preds = %list.idx.ok969
  %104 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok980:                                     ; preds = %list.idx.ok969
  %loadtmp981 = load i32, ptr %d, align 4
  %div.iszero982 = icmp eq i32 %loadtmp981, 0
  %div.ismin983 = icmp eq i32 %mul.val977, -2147483648
  %div.isneg1984 = icmp eq i32 %loadtmp981, -1
  %div.ov985 = and i1 %div.ismin983, %div.isneg1984
  %div.bad986 = or i1 %div.iszero982, %div.ov985
  br i1 %div.bad986, label %div.fail987, label %div.ok988

div.fail987:                                      ; preds = %mul.ov.ok980
  %105 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok988:                                        ; preds = %mul.ov.ok980
  %sdiv989 = sdiv i32 %mul.val977, %loadtmp981
  %add.ov.res990 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp973, i32 %sdiv989)
  %add.val991 = extractvalue { i32, i1 } %add.ov.res990, 0
  %add.ov.flag992 = extractvalue { i32, i1 } %add.ov.res990, 1
  br i1 %add.ov.flag992, label %add.ov.fail993, label %add.ov.ok994

add.ov.fail993:                                   ; preds = %div.ok988
  %106 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok994:                                     ; preds = %div.ok988
  %loadtmp995 = load i32, ptr %W, align 4
  %sub.ov.res996 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp995, i32 44)
  %sub.val997 = extractvalue { i32, i1 } %sub.ov.res996, 0
  %sub.ov.flag998 = extractvalue { i32, i1 } %sub.ov.res996, 1
  br i1 %sub.ov.flag998, label %sub.ov.fail999, label %sub.ov.ok1000

sub.ov.fail999:                                   ; preds = %add.ov.ok994
  %107 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1000:                                    ; preds = %add.ov.ok994
  %calltmp1001 = call i32 @clamp_i(i32 %add.val991, i32 12, i32 %sub.val997)
  store i32 %calltmp1001, ptr %list.elem.ptr958, align 4
  %loadtmp1002 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1003 = load i32, ptr %ei, align 4
  %sext1004 = sext i32 %loadtmp1003 to i64
  store { ptr, i64, i64 } %loadtmp1002, ptr %list.addr.tmp1005, align 8
  %list.addr.len.ptr1006 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1005, i32 0, i32 1
  %list.addr.len1007 = load i64, ptr %list.addr.len.ptr1006, align 8
  %list.addr.neg1008 = icmp slt i64 %sext1004, 0
  %list.addr.oob1009 = icmp sge i64 %sext1004, %list.addr.len1007
  %list.addr.bad1010 = or i1 %list.addr.neg1008, %list.addr.oob1009
  br i1 %list.addr.bad1010, label %list.addr.fail1011, label %list.addr.ok1012

list.addr.fail1011:                               ; preds = %sub.ov.ok1000
  %108 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1012:                                 ; preds = %sub.ov.ok1000
  %list.data.ptr1013 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1005, i32 0, i32 0
  %list.data1014 = load ptr, ptr %list.data.ptr1013, align 8
  %list.elem.ptr1015 = getelementptr i32, ptr %list.data1014, i64 %sext1004
  %loadtmp1016 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1017 = load i32, ptr %ei, align 4
  %sext1018 = sext i32 %loadtmp1017 to i64
  store { ptr, i64, i64 } %loadtmp1016, ptr %list.tmp1019, align 8
  %list.idx.len.ptr1020 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1019, i32 0, i32 1
  %list.idx.len1021 = load i64, ptr %list.idx.len.ptr1020, align 8
  %list.idx.neg1022 = icmp slt i64 %sext1018, 0
  %list.idx.oob1023 = icmp sge i64 %sext1018, %list.idx.len1021
  %list.idx.bad1024 = or i1 %list.idx.neg1022, %list.idx.oob1023
  br i1 %list.idx.bad1024, label %list.idx.fail1025, label %list.idx.ok1026

list.idx.fail1025:                                ; preds = %list.addr.ok1012
  %109 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1026:                                  ; preds = %list.addr.ok1012
  %list.data.ptr1027 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1019, i32 0, i32 0
  %list.data1028 = load ptr, ptr %list.data.ptr1027, align 8
  %list.elem.ptr1029 = getelementptr i32, ptr %list.data1028, i64 %sext1018
  %loadtmp1030 = load i32, ptr %list.elem.ptr1029, align 4
  %loadtmp1031 = load i32, ptr %dy, align 4
  %loadtmp1032 = load i32, ptr %espd, align 4
  %mul.ov.res1033 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp1031, i32 %loadtmp1032)
  %mul.val1034 = extractvalue { i32, i1 } %mul.ov.res1033, 0
  %mul.ov.flag1035 = extractvalue { i32, i1 } %mul.ov.res1033, 1
  br i1 %mul.ov.flag1035, label %mul.ov.fail1036, label %mul.ov.ok1037

mul.ov.fail1036:                                  ; preds = %list.idx.ok1026
  %110 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok1037:                                    ; preds = %list.idx.ok1026
  %loadtmp1038 = load i32, ptr %d, align 4
  %div.iszero1039 = icmp eq i32 %loadtmp1038, 0
  %div.ismin1040 = icmp eq i32 %mul.val1034, -2147483648
  %div.isneg11041 = icmp eq i32 %loadtmp1038, -1
  %div.ov1042 = and i1 %div.ismin1040, %div.isneg11041
  %div.bad1043 = or i1 %div.iszero1039, %div.ov1042
  br i1 %div.bad1043, label %div.fail1044, label %div.ok1045

div.fail1044:                                     ; preds = %mul.ov.ok1037
  %111 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok1045:                                       ; preds = %mul.ov.ok1037
  %sdiv1046 = sdiv i32 %mul.val1034, %loadtmp1038
  %add.ov.res1047 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1030, i32 %sdiv1046)
  %add.val1048 = extractvalue { i32, i1 } %add.ov.res1047, 0
  %add.ov.flag1049 = extractvalue { i32, i1 } %add.ov.res1047, 1
  br i1 %add.ov.flag1049, label %add.ov.fail1050, label %add.ov.ok1051

add.ov.fail1050:                                  ; preds = %div.ok1045
  %112 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1051:                                    ; preds = %div.ok1045
  %loadtmp1052 = load i32, ptr %H, align 4
  %sub.ov.res1053 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1052, i32 48)
  %sub.val1054 = extractvalue { i32, i1 } %sub.ov.res1053, 0
  %sub.ov.flag1055 = extractvalue { i32, i1 } %sub.ov.res1053, 1
  br i1 %sub.ov.flag1055, label %sub.ov.fail1056, label %sub.ov.ok1057

sub.ov.fail1056:                                  ; preds = %add.ov.ok1051
  %113 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1057:                                    ; preds = %add.ov.ok1051
  %calltmp1058 = call i32 @clamp_i(i32 %add.val1048, i32 68, i32 %sub.val1054)
  store i32 %calltmp1058, ptr %list.elem.ptr1015, align 4
  br label %if.end944

list.addr.fail1068:                               ; preds = %if.end944
  %114 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1069:                                 ; preds = %if.end944
  %list.data.ptr1070 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1062, i32 0, i32 0
  %list.data1071 = load ptr, ptr %list.data.ptr1070, align 8
  %list.elem.ptr1072 = getelementptr i32, ptr %list.data1071, i64 %sext1061
  %loadtmp1073 = load { ptr, i64, i64 }, ptr %ecd, align 8
  %loadtmp1074 = load i32, ptr %ei, align 4
  %sext1075 = sext i32 %loadtmp1074 to i64
  store { ptr, i64, i64 } %loadtmp1073, ptr %list.tmp1076, align 8
  %list.idx.len.ptr1077 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1076, i32 0, i32 1
  %list.idx.len1078 = load i64, ptr %list.idx.len.ptr1077, align 8
  %list.idx.neg1079 = icmp slt i64 %sext1075, 0
  %list.idx.oob1080 = icmp sge i64 %sext1075, %list.idx.len1078
  %list.idx.bad1081 = or i1 %list.idx.neg1079, %list.idx.oob1080
  br i1 %list.idx.bad1081, label %list.idx.fail1082, label %list.idx.ok1083

list.idx.fail1082:                                ; preds = %list.addr.ok1069
  %115 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1083:                                  ; preds = %list.addr.ok1069
  %list.data.ptr1084 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1076, i32 0, i32 0
  %list.data1085 = load ptr, ptr %list.data.ptr1084, align 8
  %list.elem.ptr1086 = getelementptr i32, ptr %list.data1085, i64 %sext1075
  %loadtmp1087 = load i32, ptr %list.elem.ptr1086, align 4
  %sub.ov.res1088 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1087, i32 1)
  %sub.val1089 = extractvalue { i32, i1 } %sub.ov.res1088, 0
  %sub.ov.flag1090 = extractvalue { i32, i1 } %sub.ov.res1088, 1
  br i1 %sub.ov.flag1090, label %sub.ov.fail1091, label %sub.ov.ok1092

sub.ov.fail1091:                                  ; preds = %list.idx.ok1083
  %116 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1092:                                    ; preds = %list.idx.ok1083
  store i32 %sub.val1089, ptr %list.elem.ptr1072, align 4
  %loadtmp1093 = load { ptr, i64, i64 }, ptr %ecd, align 8
  %loadtmp1094 = load i32, ptr %ei, align 4
  %sext1095 = sext i32 %loadtmp1094 to i64
  store { ptr, i64, i64 } %loadtmp1093, ptr %list.tmp1096, align 8
  %list.idx.len.ptr1097 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1096, i32 0, i32 1
  %list.idx.len1098 = load i64, ptr %list.idx.len.ptr1097, align 8
  %list.idx.neg1099 = icmp slt i64 %sext1095, 0
  %list.idx.oob1100 = icmp sge i64 %sext1095, %list.idx.len1098
  %list.idx.bad1101 = or i1 %list.idx.neg1099, %list.idx.oob1100
  br i1 %list.idx.bad1101, label %list.idx.fail1102, label %list.idx.ok1103

list.idx.fail1102:                                ; preds = %sub.ov.ok1092
  %117 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1103:                                  ; preds = %sub.ov.ok1092
  %list.data.ptr1104 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1096, i32 0, i32 0
  %list.data1105 = load ptr, ptr %list.data.ptr1104, align 8
  %list.elem.ptr1106 = getelementptr i32, ptr %list.data1105, i64 %sext1095
  %loadtmp1107 = load i32, ptr %list.elem.ptr1106, align 4
  %sle1108 = icmp sle i32 %loadtmp1107, 0
  br i1 %sle1108, label %land.rhs1109, label %land.end1110

land.rhs1109:                                     ; preds = %list.idx.ok1103
  %loadtmp1111 = load i32, ptr %d, align 4
  %sgt1112 = icmp sgt i32 %loadtmp1111, 0
  br label %land.end1110

land.end1110:                                     ; preds = %land.rhs1109, %list.idx.ok1103
  %land.val1113 = phi i1 [ false, %list.idx.ok1103 ], [ %sgt1112, %land.rhs1109 ]
  br i1 %land.val1113, label %if.then1114, label %if.end1115

if.then1114:                                      ; preds = %land.end1110
  %loadtmp1116 = load i32, ptr %ecx, align 4
  %loadtmp1117 = load i32, ptr %ecy, align 4
  %loadtmp1118 = load i32, ptr %dx, align 4
  %mul.ov.res1119 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp1118, i32 6)
  %mul.val1120 = extractvalue { i32, i1 } %mul.ov.res1119, 0
  %mul.ov.flag1121 = extractvalue { i32, i1 } %mul.ov.res1119, 1
  br i1 %mul.ov.flag1121, label %mul.ov.fail1122, label %mul.ov.ok1123

if.end1115:                                       ; preds = %sub.ov.ok1173, %land.end1110
  %loadtmp1175 = load i32, ptr %px, align 4
  %loadtmp1176 = load i32, ptr %py, align 4
  %loadtmp1177 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp1178 = load i32, ptr %ei, align 4
  %sext1179 = sext i32 %loadtmp1178 to i64
  store { ptr, i64, i64 } %loadtmp1177, ptr %list.tmp1180, align 8
  %list.idx.len.ptr1181 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1180, i32 0, i32 1
  %list.idx.len1182 = load i64, ptr %list.idx.len.ptr1181, align 8
  %list.idx.neg1183 = icmp slt i64 %sext1179, 0
  %list.idx.oob1184 = icmp sge i64 %sext1179, %list.idx.len1182
  %list.idx.bad1185 = or i1 %list.idx.neg1183, %list.idx.oob1184
  br i1 %list.idx.bad1185, label %list.idx.fail1186, label %list.idx.ok1187

mul.ov.fail1122:                                  ; preds = %if.then1114
  %118 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok1123:                                    ; preds = %if.then1114
  %loadtmp1124 = load i32, ptr %d, align 4
  %div.iszero1125 = icmp eq i32 %loadtmp1124, 0
  %div.ismin1126 = icmp eq i32 %mul.val1120, -2147483648
  %div.isneg11127 = icmp eq i32 %loadtmp1124, -1
  %div.ov1128 = and i1 %div.ismin1126, %div.isneg11127
  %div.bad1129 = or i1 %div.iszero1125, %div.ov1128
  br i1 %div.bad1129, label %div.fail1130, label %div.ok1131

div.fail1130:                                     ; preds = %mul.ov.ok1123
  %119 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok1131:                                       ; preds = %mul.ov.ok1123
  %sdiv1132 = sdiv i32 %mul.val1120, %loadtmp1124
  %loadtmp1133 = load i32, ptr %dy, align 4
  %mul.ov.res1134 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp1133, i32 6)
  %mul.val1135 = extractvalue { i32, i1 } %mul.ov.res1134, 0
  %mul.ov.flag1136 = extractvalue { i32, i1 } %mul.ov.res1134, 1
  br i1 %mul.ov.flag1136, label %mul.ov.fail1137, label %mul.ov.ok1138

mul.ov.fail1137:                                  ; preds = %div.ok1131
  %120 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok1138:                                    ; preds = %div.ok1131
  %loadtmp1139 = load i32, ptr %d, align 4
  %div.iszero1140 = icmp eq i32 %loadtmp1139, 0
  %div.ismin1141 = icmp eq i32 %mul.val1135, -2147483648
  %div.isneg11142 = icmp eq i32 %loadtmp1139, -1
  %div.ov1143 = and i1 %div.ismin1141, %div.isneg11142
  %div.bad1144 = or i1 %div.iszero1140, %div.ov1143
  br i1 %div.bad1144, label %div.fail1145, label %div.ok1146

div.fail1145:                                     ; preds = %mul.ov.ok1138
  %121 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok1146:                                       ; preds = %mul.ov.ok1138
  %sdiv1147 = sdiv i32 %mul.val1135, %loadtmp1139
  %loadtmp1148 = load i32, ptr %MAX_B, align 4
  call void @spawn_bullet(ptr %bx, ptr %by, ptr %bvx, ptr %bvy, ptr %balive, ptr %bteam, i32 %loadtmp1116, i32 %loadtmp1117, i32 %sdiv1132, i32 %sdiv1147, i32 1, i32 %loadtmp1148)
  %loadtmp1149 = load { ptr, i64, i64 }, ptr %ecd, align 8
  %loadtmp1150 = load i32, ptr %ei, align 4
  %sext1151 = sext i32 %loadtmp1150 to i64
  store { ptr, i64, i64 } %loadtmp1149, ptr %list.addr.tmp1152, align 8
  %list.addr.len.ptr1153 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1152, i32 0, i32 1
  %list.addr.len1154 = load i64, ptr %list.addr.len.ptr1153, align 8
  %list.addr.neg1155 = icmp slt i64 %sext1151, 0
  %list.addr.oob1156 = icmp sge i64 %sext1151, %list.addr.len1154
  %list.addr.bad1157 = or i1 %list.addr.neg1155, %list.addr.oob1156
  br i1 %list.addr.bad1157, label %list.addr.fail1158, label %list.addr.ok1159

list.addr.fail1158:                               ; preds = %div.ok1146
  %122 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1159:                                 ; preds = %div.ok1146
  %list.data.ptr1160 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1152, i32 0, i32 0
  %list.data1161 = load ptr, ptr %list.data.ptr1160, align 8
  %list.elem.ptr1162 = getelementptr i32, ptr %list.data1161, i64 %sext1151
  %loadtmp1163 = load i32, ptr %wave, align 4
  %mul.ov.res1164 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp1163, i32 4)
  %mul.val1165 = extractvalue { i32, i1 } %mul.ov.res1164, 0
  %mul.ov.flag1166 = extractvalue { i32, i1 } %mul.ov.res1164, 1
  br i1 %mul.ov.flag1166, label %mul.ov.fail1167, label %mul.ov.ok1168

mul.ov.fail1167:                                  ; preds = %list.addr.ok1159
  %123 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok1168:                                    ; preds = %list.addr.ok1159
  %sub.ov.res1169 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 95, i32 %mul.val1165)
  %sub.val1170 = extractvalue { i32, i1 } %sub.ov.res1169, 0
  %sub.ov.flag1171 = extractvalue { i32, i1 } %sub.ov.res1169, 1
  br i1 %sub.ov.flag1171, label %sub.ov.fail1172, label %sub.ov.ok1173

sub.ov.fail1172:                                  ; preds = %mul.ov.ok1168
  %124 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1173:                                    ; preds = %mul.ov.ok1168
  %calltmp1174 = call i32 @clamp_i(i32 %sub.val1170, i32 38, i32 95)
  store i32 %calltmp1174, ptr %list.elem.ptr1162, align 4
  br label %if.end1115

list.idx.fail1186:                                ; preds = %if.end1115
  %125 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1187:                                  ; preds = %if.end1115
  %list.data.ptr1188 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1180, i32 0, i32 0
  %list.data1189 = load ptr, ptr %list.data.ptr1188, align 8
  %list.elem.ptr1190 = getelementptr i32, ptr %list.data1189, i64 %sext1179
  %loadtmp1191 = load i32, ptr %list.elem.ptr1190, align 4
  %loadtmp1192 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1193 = load i32, ptr %ei, align 4
  %sext1194 = sext i32 %loadtmp1193 to i64
  store { ptr, i64, i64 } %loadtmp1192, ptr %list.tmp1195, align 8
  %list.idx.len.ptr1196 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1195, i32 0, i32 1
  %list.idx.len1197 = load i64, ptr %list.idx.len.ptr1196, align 8
  %list.idx.neg1198 = icmp slt i64 %sext1194, 0
  %list.idx.oob1199 = icmp sge i64 %sext1194, %list.idx.len1197
  %list.idx.bad1200 = or i1 %list.idx.neg1198, %list.idx.oob1199
  br i1 %list.idx.bad1200, label %list.idx.fail1201, label %list.idx.ok1202

list.idx.fail1201:                                ; preds = %list.idx.ok1187
  %126 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1202:                                  ; preds = %list.idx.ok1187
  %list.data.ptr1203 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1195, i32 0, i32 0
  %list.data1204 = load ptr, ptr %list.data.ptr1203, align 8
  %list.elem.ptr1205 = getelementptr i32, ptr %list.data1204, i64 %sext1194
  %loadtmp1206 = load i32, ptr %list.elem.ptr1205, align 4
  %calltmp1207 = call i1 @box_hit(i32 %loadtmp1175, i32 %loadtmp1176, i32 32, i32 32, i32 %loadtmp1191, i32 %loadtmp1206, i32 32, i32 32)
  br i1 %calltmp1207, label %land.rhs1208, label %land.end1209

land.rhs1208:                                     ; preds = %list.idx.ok1202
  %loadtmp1210 = load i32, ptr %shield, align 4
  %sle1211 = icmp sle i32 %loadtmp1210, 0
  br label %land.end1209

land.end1209:                                     ; preds = %land.rhs1208, %list.idx.ok1202
  %land.val1212 = phi i1 [ false, %list.idx.ok1202 ], [ %sle1211, %land.rhs1208 ]
  br i1 %land.val1212, label %if.then1213, label %if.end1214

if.then1213:                                      ; preds = %land.end1209
  %loadtmp1215 = load i32, ptr %php, align 4
  %sub.ov.res1216 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1215, i32 1)
  %sub.val1217 = extractvalue { i32, i1 } %sub.ov.res1216, 0
  %sub.ov.flag1218 = extractvalue { i32, i1 } %sub.ov.res1216, 1
  br i1 %sub.ov.flag1218, label %sub.ov.fail1219, label %sub.ov.ok1220

if.end1214:                                       ; preds = %sub.ov.ok1220, %land.end1209
  br label %if.end851

sub.ov.fail1219:                                  ; preds = %if.then1213
  %127 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1220:                                    ; preds = %if.then1213
  store i32 %sub.val1217, ptr %php, align 4
  store i32 4, ptr %shake, align 4
  br label %if.end1214

add.ov.fail1225:                                  ; preds = %if.end851
  %128 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1226:                                    ; preds = %if.end851
  store i32 %add.val1223, ptr %ei, align 4
  br label %while.cond828

while.cond1227:                                   ; preds = %add.ov.ok2121, %while.exit830
  %loadtmp1230 = load i32, ptr %bi, align 4
  %loadtmp1231 = load i32, ptr %MAX_B, align 4
  %slt1232 = icmp slt i32 %loadtmp1230, %loadtmp1231
  br i1 %slt1232, label %while.body1228, label %while.exit1229

while.body1228:                                   ; preds = %while.cond1227
  %loadtmp1233 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp1234 = load i32, ptr %bi, align 4
  %sext1235 = sext i32 %loadtmp1234 to i64
  store { ptr, i64, i64 } %loadtmp1233, ptr %list.tmp1236, align 8
  %list.idx.len.ptr1237 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1236, i32 0, i32 1
  %list.idx.len1238 = load i64, ptr %list.idx.len.ptr1237, align 8
  %list.idx.neg1239 = icmp slt i64 %sext1235, 0
  %list.idx.oob1240 = icmp sge i64 %sext1235, %list.idx.len1238
  %list.idx.bad1241 = or i1 %list.idx.neg1239, %list.idx.oob1240
  br i1 %list.idx.bad1241, label %list.idx.fail1242, label %list.idx.ok1243

while.exit1229:                                   ; preds = %while.cond1227
  %loadtmp2122 = load i32, ptr %pu_on, align 4
  %eq2123 = icmp eq i32 %loadtmp2122, 1
  br i1 %eq2123, label %land.rhs2124, label %land.end2125

list.idx.fail1242:                                ; preds = %while.body1228
  %129 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1243:                                  ; preds = %while.body1228
  %list.data.ptr1244 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1236, i32 0, i32 0
  %list.data1245 = load ptr, ptr %list.data.ptr1244, align 8
  %list.elem.ptr1246 = getelementptr i32, ptr %list.data1245, i64 %sext1235
  %loadtmp1247 = load i32, ptr %list.elem.ptr1246, align 4
  %eq1248 = icmp eq i32 %loadtmp1247, 1
  br i1 %eq1248, label %if.then1249, label %if.end1250

if.then1249:                                      ; preds = %list.idx.ok1243
  %loadtmp1251 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1252 = load i32, ptr %bi, align 4
  %sext1253 = sext i32 %loadtmp1252 to i64
  store { ptr, i64, i64 } %loadtmp1251, ptr %list.addr.tmp1254, align 8
  %list.addr.len.ptr1255 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1254, i32 0, i32 1
  %list.addr.len1256 = load i64, ptr %list.addr.len.ptr1255, align 8
  %list.addr.neg1257 = icmp slt i64 %sext1253, 0
  %list.addr.oob1258 = icmp sge i64 %sext1253, %list.addr.len1256
  %list.addr.bad1259 = or i1 %list.addr.neg1257, %list.addr.oob1258
  br i1 %list.addr.bad1259, label %list.addr.fail1260, label %list.addr.ok1261

if.end1250:                                       ; preds = %if.end1487, %list.idx.ok1243
  %loadtmp2116 = load i32, ptr %bi, align 4
  %add.ov.res2117 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2116, i32 1)
  %add.val2118 = extractvalue { i32, i1 } %add.ov.res2117, 0
  %add.ov.flag2119 = extractvalue { i32, i1 } %add.ov.res2117, 1
  br i1 %add.ov.flag2119, label %add.ov.fail2120, label %add.ov.ok2121

list.addr.fail1260:                               ; preds = %if.then1249
  %130 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1261:                                 ; preds = %if.then1249
  %list.data.ptr1262 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1254, i32 0, i32 0
  %list.data1263 = load ptr, ptr %list.data.ptr1262, align 8
  %list.elem.ptr1264 = getelementptr i32, ptr %list.data1263, i64 %sext1253
  %loadtmp1265 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1266 = load i32, ptr %bi, align 4
  %sext1267 = sext i32 %loadtmp1266 to i64
  store { ptr, i64, i64 } %loadtmp1265, ptr %list.tmp1268, align 8
  %list.idx.len.ptr1269 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1268, i32 0, i32 1
  %list.idx.len1270 = load i64, ptr %list.idx.len.ptr1269, align 8
  %list.idx.neg1271 = icmp slt i64 %sext1267, 0
  %list.idx.oob1272 = icmp sge i64 %sext1267, %list.idx.len1270
  %list.idx.bad1273 = or i1 %list.idx.neg1271, %list.idx.oob1272
  br i1 %list.idx.bad1273, label %list.idx.fail1274, label %list.idx.ok1275

list.idx.fail1274:                                ; preds = %list.addr.ok1261
  %131 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1275:                                  ; preds = %list.addr.ok1261
  %list.data.ptr1276 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1268, i32 0, i32 0
  %list.data1277 = load ptr, ptr %list.data.ptr1276, align 8
  %list.elem.ptr1278 = getelementptr i32, ptr %list.data1277, i64 %sext1267
  %loadtmp1279 = load i32, ptr %list.elem.ptr1278, align 4
  %loadtmp1280 = load { ptr, i64, i64 }, ptr %bvx, align 8
  %loadtmp1281 = load i32, ptr %bi, align 4
  %sext1282 = sext i32 %loadtmp1281 to i64
  store { ptr, i64, i64 } %loadtmp1280, ptr %list.tmp1283, align 8
  %list.idx.len.ptr1284 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1283, i32 0, i32 1
  %list.idx.len1285 = load i64, ptr %list.idx.len.ptr1284, align 8
  %list.idx.neg1286 = icmp slt i64 %sext1282, 0
  %list.idx.oob1287 = icmp sge i64 %sext1282, %list.idx.len1285
  %list.idx.bad1288 = or i1 %list.idx.neg1286, %list.idx.oob1287
  br i1 %list.idx.bad1288, label %list.idx.fail1289, label %list.idx.ok1290

list.idx.fail1289:                                ; preds = %list.idx.ok1275
  %132 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1290:                                  ; preds = %list.idx.ok1275
  %list.data.ptr1291 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1283, i32 0, i32 0
  %list.data1292 = load ptr, ptr %list.data.ptr1291, align 8
  %list.elem.ptr1293 = getelementptr i32, ptr %list.data1292, i64 %sext1282
  %loadtmp1294 = load i32, ptr %list.elem.ptr1293, align 4
  %add.ov.res1295 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1279, i32 %loadtmp1294)
  %add.val1296 = extractvalue { i32, i1 } %add.ov.res1295, 0
  %add.ov.flag1297 = extractvalue { i32, i1 } %add.ov.res1295, 1
  br i1 %add.ov.flag1297, label %add.ov.fail1298, label %add.ov.ok1299

add.ov.fail1298:                                  ; preds = %list.idx.ok1290
  %133 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1299:                                    ; preds = %list.idx.ok1290
  store i32 %add.val1296, ptr %list.elem.ptr1264, align 4
  %loadtmp1300 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1301 = load i32, ptr %bi, align 4
  %sext1302 = sext i32 %loadtmp1301 to i64
  store { ptr, i64, i64 } %loadtmp1300, ptr %list.addr.tmp1303, align 8
  %list.addr.len.ptr1304 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1303, i32 0, i32 1
  %list.addr.len1305 = load i64, ptr %list.addr.len.ptr1304, align 8
  %list.addr.neg1306 = icmp slt i64 %sext1302, 0
  %list.addr.oob1307 = icmp sge i64 %sext1302, %list.addr.len1305
  %list.addr.bad1308 = or i1 %list.addr.neg1306, %list.addr.oob1307
  br i1 %list.addr.bad1308, label %list.addr.fail1309, label %list.addr.ok1310

list.addr.fail1309:                               ; preds = %add.ov.ok1299
  %134 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1310:                                 ; preds = %add.ov.ok1299
  %list.data.ptr1311 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1303, i32 0, i32 0
  %list.data1312 = load ptr, ptr %list.data.ptr1311, align 8
  %list.elem.ptr1313 = getelementptr i32, ptr %list.data1312, i64 %sext1302
  %loadtmp1314 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1315 = load i32, ptr %bi, align 4
  %sext1316 = sext i32 %loadtmp1315 to i64
  store { ptr, i64, i64 } %loadtmp1314, ptr %list.tmp1317, align 8
  %list.idx.len.ptr1318 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1317, i32 0, i32 1
  %list.idx.len1319 = load i64, ptr %list.idx.len.ptr1318, align 8
  %list.idx.neg1320 = icmp slt i64 %sext1316, 0
  %list.idx.oob1321 = icmp sge i64 %sext1316, %list.idx.len1319
  %list.idx.bad1322 = or i1 %list.idx.neg1320, %list.idx.oob1321
  br i1 %list.idx.bad1322, label %list.idx.fail1323, label %list.idx.ok1324

list.idx.fail1323:                                ; preds = %list.addr.ok1310
  %135 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1324:                                  ; preds = %list.addr.ok1310
  %list.data.ptr1325 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1317, i32 0, i32 0
  %list.data1326 = load ptr, ptr %list.data.ptr1325, align 8
  %list.elem.ptr1327 = getelementptr i32, ptr %list.data1326, i64 %sext1316
  %loadtmp1328 = load i32, ptr %list.elem.ptr1327, align 4
  %loadtmp1329 = load { ptr, i64, i64 }, ptr %bvy, align 8
  %loadtmp1330 = load i32, ptr %bi, align 4
  %sext1331 = sext i32 %loadtmp1330 to i64
  store { ptr, i64, i64 } %loadtmp1329, ptr %list.tmp1332, align 8
  %list.idx.len.ptr1333 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1332, i32 0, i32 1
  %list.idx.len1334 = load i64, ptr %list.idx.len.ptr1333, align 8
  %list.idx.neg1335 = icmp slt i64 %sext1331, 0
  %list.idx.oob1336 = icmp sge i64 %sext1331, %list.idx.len1334
  %list.idx.bad1337 = or i1 %list.idx.neg1335, %list.idx.oob1336
  br i1 %list.idx.bad1337, label %list.idx.fail1338, label %list.idx.ok1339

list.idx.fail1338:                                ; preds = %list.idx.ok1324
  %136 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1339:                                  ; preds = %list.idx.ok1324
  %list.data.ptr1340 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1332, i32 0, i32 0
  %list.data1341 = load ptr, ptr %list.data.ptr1340, align 8
  %list.elem.ptr1342 = getelementptr i32, ptr %list.data1341, i64 %sext1331
  %loadtmp1343 = load i32, ptr %list.elem.ptr1342, align 4
  %add.ov.res1344 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1328, i32 %loadtmp1343)
  %add.val1345 = extractvalue { i32, i1 } %add.ov.res1344, 0
  %add.ov.flag1346 = extractvalue { i32, i1 } %add.ov.res1344, 1
  br i1 %add.ov.flag1346, label %add.ov.fail1347, label %add.ov.ok1348

add.ov.fail1347:                                  ; preds = %list.idx.ok1339
  %137 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1348:                                    ; preds = %list.idx.ok1339
  store i32 %add.val1345, ptr %list.elem.ptr1313, align 4
  %loadtmp1349 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1350 = load i32, ptr %bi, align 4
  %sext1351 = sext i32 %loadtmp1350 to i64
  store { ptr, i64, i64 } %loadtmp1349, ptr %list.tmp1352, align 8
  %list.idx.len.ptr1353 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1352, i32 0, i32 1
  %list.idx.len1354 = load i64, ptr %list.idx.len.ptr1353, align 8
  %list.idx.neg1355 = icmp slt i64 %sext1351, 0
  %list.idx.oob1356 = icmp sge i64 %sext1351, %list.idx.len1354
  %list.idx.bad1357 = or i1 %list.idx.neg1355, %list.idx.oob1356
  br i1 %list.idx.bad1357, label %list.idx.fail1358, label %list.idx.ok1359

list.idx.fail1358:                                ; preds = %add.ov.ok1348
  %138 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1359:                                  ; preds = %add.ov.ok1348
  %list.data.ptr1360 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1352, i32 0, i32 0
  %list.data1361 = load ptr, ptr %list.data.ptr1360, align 8
  %list.elem.ptr1362 = getelementptr i32, ptr %list.data1361, i64 %sext1351
  %loadtmp1363 = load i32, ptr %list.elem.ptr1362, align 4
  %slt1364 = icmp slt i32 %loadtmp1363, 6
  br i1 %slt1364, label %lor.end1366, label %lor.rhs1365

lor.rhs1365:                                      ; preds = %list.idx.ok1359
  %loadtmp1367 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1368 = load i32, ptr %bi, align 4
  %sext1369 = sext i32 %loadtmp1368 to i64
  store { ptr, i64, i64 } %loadtmp1367, ptr %list.tmp1370, align 8
  %list.idx.len.ptr1371 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1370, i32 0, i32 1
  %list.idx.len1372 = load i64, ptr %list.idx.len.ptr1371, align 8
  %list.idx.neg1373 = icmp slt i64 %sext1369, 0
  %list.idx.oob1374 = icmp sge i64 %sext1369, %list.idx.len1372
  %list.idx.bad1375 = or i1 %list.idx.neg1373, %list.idx.oob1374
  br i1 %list.idx.bad1375, label %list.idx.fail1376, label %list.idx.ok1377

lor.end1366:                                      ; preds = %sub.ov.ok1387, %list.idx.ok1359
  %lor.val1389 = phi i1 [ true, %list.idx.ok1359 ], [ %sgt1388, %sub.ov.ok1387 ]
  br i1 %lor.val1389, label %lor.end1391, label %lor.rhs1390

list.idx.fail1376:                                ; preds = %lor.rhs1365
  %139 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1377:                                  ; preds = %lor.rhs1365
  %list.data.ptr1378 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1370, i32 0, i32 0
  %list.data1379 = load ptr, ptr %list.data.ptr1378, align 8
  %list.elem.ptr1380 = getelementptr i32, ptr %list.data1379, i64 %sext1369
  %loadtmp1381 = load i32, ptr %list.elem.ptr1380, align 4
  %loadtmp1382 = load i32, ptr %W, align 4
  %sub.ov.res1383 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1382, i32 6)
  %sub.val1384 = extractvalue { i32, i1 } %sub.ov.res1383, 0
  %sub.ov.flag1385 = extractvalue { i32, i1 } %sub.ov.res1383, 1
  br i1 %sub.ov.flag1385, label %sub.ov.fail1386, label %sub.ov.ok1387

sub.ov.fail1386:                                  ; preds = %list.idx.ok1377
  %140 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1387:                                    ; preds = %list.idx.ok1377
  %sgt1388 = icmp sgt i32 %loadtmp1381, %sub.val1384
  br label %lor.end1366

lor.rhs1390:                                      ; preds = %lor.end1366
  %loadtmp1392 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1393 = load i32, ptr %bi, align 4
  %sext1394 = sext i32 %loadtmp1393 to i64
  store { ptr, i64, i64 } %loadtmp1392, ptr %list.tmp1395, align 8
  %list.idx.len.ptr1396 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1395, i32 0, i32 1
  %list.idx.len1397 = load i64, ptr %list.idx.len.ptr1396, align 8
  %list.idx.neg1398 = icmp slt i64 %sext1394, 0
  %list.idx.oob1399 = icmp sge i64 %sext1394, %list.idx.len1397
  %list.idx.bad1400 = or i1 %list.idx.neg1398, %list.idx.oob1399
  br i1 %list.idx.bad1400, label %list.idx.fail1401, label %list.idx.ok1402

lor.end1391:                                      ; preds = %list.idx.ok1402, %lor.end1366
  %lor.val1408 = phi i1 [ true, %lor.end1366 ], [ %slt1407, %list.idx.ok1402 ]
  br i1 %lor.val1408, label %lor.end1410, label %lor.rhs1409

list.idx.fail1401:                                ; preds = %lor.rhs1390
  %141 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1402:                                  ; preds = %lor.rhs1390
  %list.data.ptr1403 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1395, i32 0, i32 0
  %list.data1404 = load ptr, ptr %list.data.ptr1403, align 8
  %list.elem.ptr1405 = getelementptr i32, ptr %list.data1404, i64 %sext1394
  %loadtmp1406 = load i32, ptr %list.elem.ptr1405, align 4
  %slt1407 = icmp slt i32 %loadtmp1406, 60
  br label %lor.end1391

lor.rhs1409:                                      ; preds = %lor.end1391
  %loadtmp1411 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1412 = load i32, ptr %bi, align 4
  %sext1413 = sext i32 %loadtmp1412 to i64
  store { ptr, i64, i64 } %loadtmp1411, ptr %list.tmp1414, align 8
  %list.idx.len.ptr1415 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1414, i32 0, i32 1
  %list.idx.len1416 = load i64, ptr %list.idx.len.ptr1415, align 8
  %list.idx.neg1417 = icmp slt i64 %sext1413, 0
  %list.idx.oob1418 = icmp sge i64 %sext1413, %list.idx.len1416
  %list.idx.bad1419 = or i1 %list.idx.neg1417, %list.idx.oob1418
  br i1 %list.idx.bad1419, label %list.idx.fail1420, label %list.idx.ok1421

lor.end1410:                                      ; preds = %sub.ov.ok1431, %lor.end1391
  %lor.val1433 = phi i1 [ true, %lor.end1391 ], [ %sgt1432, %sub.ov.ok1431 ]
  br i1 %lor.val1433, label %if.then1434, label %if.end1435

list.idx.fail1420:                                ; preds = %lor.rhs1409
  %142 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1421:                                  ; preds = %lor.rhs1409
  %list.data.ptr1422 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1414, i32 0, i32 0
  %list.data1423 = load ptr, ptr %list.data.ptr1422, align 8
  %list.elem.ptr1424 = getelementptr i32, ptr %list.data1423, i64 %sext1413
  %loadtmp1425 = load i32, ptr %list.elem.ptr1424, align 4
  %loadtmp1426 = load i32, ptr %H, align 4
  %sub.ov.res1427 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1426, i32 6)
  %sub.val1428 = extractvalue { i32, i1 } %sub.ov.res1427, 0
  %sub.ov.flag1429 = extractvalue { i32, i1 } %sub.ov.res1427, 1
  br i1 %sub.ov.flag1429, label %sub.ov.fail1430, label %sub.ov.ok1431

sub.ov.fail1430:                                  ; preds = %list.idx.ok1421
  %143 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1431:                                    ; preds = %list.idx.ok1421
  %sgt1432 = icmp sgt i32 %loadtmp1425, %sub.val1428
  br label %lor.end1410

if.then1434:                                      ; preds = %lor.end1410
  %loadtmp1436 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp1437 = load i32, ptr %bi, align 4
  %sext1438 = sext i32 %loadtmp1437 to i64
  store { ptr, i64, i64 } %loadtmp1436, ptr %list.addr.tmp1439, align 8
  %list.addr.len.ptr1440 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1439, i32 0, i32 1
  %list.addr.len1441 = load i64, ptr %list.addr.len.ptr1440, align 8
  %list.addr.neg1442 = icmp slt i64 %sext1438, 0
  %list.addr.oob1443 = icmp sge i64 %sext1438, %list.addr.len1441
  %list.addr.bad1444 = or i1 %list.addr.neg1442, %list.addr.oob1443
  br i1 %list.addr.bad1444, label %list.addr.fail1445, label %list.addr.ok1446

if.end1435:                                       ; preds = %list.addr.ok1446, %lor.end1410
  %loadtmp1450 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp1451 = load i32, ptr %bi, align 4
  %sext1452 = sext i32 %loadtmp1451 to i64
  store { ptr, i64, i64 } %loadtmp1450, ptr %list.tmp1453, align 8
  %list.idx.len.ptr1454 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1453, i32 0, i32 1
  %list.idx.len1455 = load i64, ptr %list.idx.len.ptr1454, align 8
  %list.idx.neg1456 = icmp slt i64 %sext1452, 0
  %list.idx.oob1457 = icmp sge i64 %sext1452, %list.idx.len1455
  %list.idx.bad1458 = or i1 %list.idx.neg1456, %list.idx.oob1457
  br i1 %list.idx.bad1458, label %list.idx.fail1459, label %list.idx.ok1460

list.addr.fail1445:                               ; preds = %if.then1434
  %144 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1446:                                 ; preds = %if.then1434
  %list.data.ptr1447 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1439, i32 0, i32 0
  %list.data1448 = load ptr, ptr %list.data.ptr1447, align 8
  %list.elem.ptr1449 = getelementptr i32, ptr %list.data1448, i64 %sext1438
  store i32 0, ptr %list.elem.ptr1449, align 4
  br label %if.end1435

list.idx.fail1459:                                ; preds = %if.end1435
  %145 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1460:                                  ; preds = %if.end1435
  %list.data.ptr1461 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1453, i32 0, i32 0
  %list.data1462 = load ptr, ptr %list.data.ptr1461, align 8
  %list.elem.ptr1463 = getelementptr i32, ptr %list.data1462, i64 %sext1452
  %loadtmp1464 = load i32, ptr %list.elem.ptr1463, align 4
  %eq1465 = icmp eq i32 %loadtmp1464, 1
  br i1 %eq1465, label %land.rhs1466, label %land.end1467

land.rhs1466:                                     ; preds = %list.idx.ok1460
  %loadtmp1468 = load { ptr, i64, i64 }, ptr %bteam, align 8
  %loadtmp1469 = load i32, ptr %bi, align 4
  %sext1470 = sext i32 %loadtmp1469 to i64
  store { ptr, i64, i64 } %loadtmp1468, ptr %list.tmp1471, align 8
  %list.idx.len.ptr1472 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1471, i32 0, i32 1
  %list.idx.len1473 = load i64, ptr %list.idx.len.ptr1472, align 8
  %list.idx.neg1474 = icmp slt i64 %sext1470, 0
  %list.idx.oob1475 = icmp sge i64 %sext1470, %list.idx.len1473
  %list.idx.bad1476 = or i1 %list.idx.neg1474, %list.idx.oob1475
  br i1 %list.idx.bad1476, label %list.idx.fail1477, label %list.idx.ok1478

land.end1467:                                     ; preds = %list.idx.ok1478, %list.idx.ok1460
  %land.val1484 = phi i1 [ false, %list.idx.ok1460 ], [ %eq1483, %list.idx.ok1478 ]
  br i1 %land.val1484, label %if.then1485, label %if.else1486

list.idx.fail1477:                                ; preds = %land.rhs1466
  %146 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1478:                                  ; preds = %land.rhs1466
  %list.data.ptr1479 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1471, i32 0, i32 0
  %list.data1480 = load ptr, ptr %list.data.ptr1479, align 8
  %list.elem.ptr1481 = getelementptr i32, ptr %list.data1480, i64 %sext1470
  %loadtmp1482 = load i32, ptr %list.elem.ptr1481, align 4
  %eq1483 = icmp eq i32 %loadtmp1482, 0
  br label %land.end1467

if.then1485:                                      ; preds = %land.end1467
  %loadtmp1488 = load i32, ptr %boss_hp, align 4
  %sgt1489 = icmp sgt i32 %loadtmp1488, 0
  br i1 %sgt1489, label %land.rhs1490, label %land.end1491

if.else1486:                                      ; preds = %land.end1467
  %loadtmp2001 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp2002 = load i32, ptr %bi, align 4
  %sext2003 = sext i32 %loadtmp2002 to i64
  store { ptr, i64, i64 } %loadtmp2001, ptr %list.tmp2004, align 8
  %list.idx.len.ptr2005 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2004, i32 0, i32 1
  %list.idx.len2006 = load i64, ptr %list.idx.len.ptr2005, align 8
  %list.idx.neg2007 = icmp slt i64 %sext2003, 0
  %list.idx.oob2008 = icmp sge i64 %sext2003, %list.idx.len2006
  %list.idx.bad2009 = or i1 %list.idx.neg2007, %list.idx.oob2008
  br i1 %list.idx.bad2009, label %list.idx.fail2010, label %list.idx.ok2011

if.end1487:                                       ; preds = %if.end2037, %while.exit1642
  br label %if.end1250

land.rhs1490:                                     ; preds = %if.then1485
  %loadtmp1492 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1493 = load i32, ptr %bi, align 4
  %sext1494 = sext i32 %loadtmp1493 to i64
  store { ptr, i64, i64 } %loadtmp1492, ptr %list.tmp1495, align 8
  %list.idx.len.ptr1496 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1495, i32 0, i32 1
  %list.idx.len1497 = load i64, ptr %list.idx.len.ptr1496, align 8
  %list.idx.neg1498 = icmp slt i64 %sext1494, 0
  %list.idx.oob1499 = icmp sge i64 %sext1494, %list.idx.len1497
  %list.idx.bad1500 = or i1 %list.idx.neg1498, %list.idx.oob1499
  br i1 %list.idx.bad1500, label %list.idx.fail1501, label %list.idx.ok1502

land.end1491:                                     ; preds = %sub.ov.ok1531, %if.then1485
  %land.val1535 = phi i1 [ false, %if.then1485 ], [ %calltmp1534, %sub.ov.ok1531 ]
  br i1 %land.val1535, label %if.then1536, label %if.end1537

list.idx.fail1501:                                ; preds = %land.rhs1490
  %147 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1502:                                  ; preds = %land.rhs1490
  %list.data.ptr1503 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1495, i32 0, i32 0
  %list.data1504 = load ptr, ptr %list.data.ptr1503, align 8
  %list.elem.ptr1505 = getelementptr i32, ptr %list.data1504, i64 %sext1494
  %loadtmp1506 = load i32, ptr %list.elem.ptr1505, align 4
  %sub.ov.res1507 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1506, i32 5)
  %sub.val1508 = extractvalue { i32, i1 } %sub.ov.res1507, 0
  %sub.ov.flag1509 = extractvalue { i32, i1 } %sub.ov.res1507, 1
  br i1 %sub.ov.flag1509, label %sub.ov.fail1510, label %sub.ov.ok1511

sub.ov.fail1510:                                  ; preds = %list.idx.ok1502
  %148 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1511:                                    ; preds = %list.idx.ok1502
  %loadtmp1512 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1513 = load i32, ptr %bi, align 4
  %sext1514 = sext i32 %loadtmp1513 to i64
  store { ptr, i64, i64 } %loadtmp1512, ptr %list.tmp1515, align 8
  %list.idx.len.ptr1516 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1515, i32 0, i32 1
  %list.idx.len1517 = load i64, ptr %list.idx.len.ptr1516, align 8
  %list.idx.neg1518 = icmp slt i64 %sext1514, 0
  %list.idx.oob1519 = icmp sge i64 %sext1514, %list.idx.len1517
  %list.idx.bad1520 = or i1 %list.idx.neg1518, %list.idx.oob1519
  br i1 %list.idx.bad1520, label %list.idx.fail1521, label %list.idx.ok1522

list.idx.fail1521:                                ; preds = %sub.ov.ok1511
  %149 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1522:                                  ; preds = %sub.ov.ok1511
  %list.data.ptr1523 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1515, i32 0, i32 0
  %list.data1524 = load ptr, ptr %list.data.ptr1523, align 8
  %list.elem.ptr1525 = getelementptr i32, ptr %list.data1524, i64 %sext1514
  %loadtmp1526 = load i32, ptr %list.elem.ptr1525, align 4
  %sub.ov.res1527 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1526, i32 5)
  %sub.val1528 = extractvalue { i32, i1 } %sub.ov.res1527, 0
  %sub.ov.flag1529 = extractvalue { i32, i1 } %sub.ov.res1527, 1
  br i1 %sub.ov.flag1529, label %sub.ov.fail1530, label %sub.ov.ok1531

sub.ov.fail1530:                                  ; preds = %list.idx.ok1522
  %150 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1531:                                    ; preds = %list.idx.ok1522
  %loadtmp1532 = load i32, ptr %boss_x, align 4
  %loadtmp1533 = load i32, ptr %boss_y, align 4
  %calltmp1534 = call i1 @box_hit(i32 %sub.val1508, i32 %sub.val1528, i32 10, i32 10, i32 %loadtmp1532, i32 %loadtmp1533, i32 100, i32 74)
  br label %land.end1491

if.then1536:                                      ; preds = %land.end1491
  %loadtmp1538 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp1539 = load i32, ptr %bi, align 4
  %sext1540 = sext i32 %loadtmp1539 to i64
  store { ptr, i64, i64 } %loadtmp1538, ptr %list.addr.tmp1541, align 8
  %list.addr.len.ptr1542 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1541, i32 0, i32 1
  %list.addr.len1543 = load i64, ptr %list.addr.len.ptr1542, align 8
  %list.addr.neg1544 = icmp slt i64 %sext1540, 0
  %list.addr.oob1545 = icmp sge i64 %sext1540, %list.addr.len1543
  %list.addr.bad1546 = or i1 %list.addr.neg1544, %list.addr.oob1545
  br i1 %list.addr.bad1546, label %list.addr.fail1547, label %list.addr.ok1548

if.end1537:                                       ; preds = %if.end1593, %land.end1491
  store i32 0, ptr %ei, align 4
  br label %while.cond1640

list.addr.fail1547:                               ; preds = %if.then1536
  %151 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1548:                                 ; preds = %if.then1536
  %list.data.ptr1549 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1541, i32 0, i32 0
  %list.data1550 = load ptr, ptr %list.data.ptr1549, align 8
  %list.elem.ptr1551 = getelementptr i32, ptr %list.data1550, i64 %sext1540
  store i32 0, ptr %list.elem.ptr1551, align 4
  %loadtmp1552 = load i32, ptr %boss_hp, align 4
  %sub.ov.res1553 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1552, i32 1)
  %sub.val1554 = extractvalue { i32, i1 } %sub.ov.res1553, 0
  %sub.ov.flag1555 = extractvalue { i32, i1 } %sub.ov.res1553, 1
  br i1 %sub.ov.flag1555, label %sub.ov.fail1556, label %sub.ov.ok1557

sub.ov.fail1556:                                  ; preds = %list.addr.ok1548
  %152 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1557:                                    ; preds = %list.addr.ok1548
  store i32 %sub.val1554, ptr %boss_hp, align 4
  %loadtmp1558 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1559 = load i32, ptr %bi, align 4
  %sext1560 = sext i32 %loadtmp1559 to i64
  store { ptr, i64, i64 } %loadtmp1558, ptr %list.tmp1561, align 8
  %list.idx.len.ptr1562 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1561, i32 0, i32 1
  %list.idx.len1563 = load i64, ptr %list.idx.len.ptr1562, align 8
  %list.idx.neg1564 = icmp slt i64 %sext1560, 0
  %list.idx.oob1565 = icmp sge i64 %sext1560, %list.idx.len1563
  %list.idx.bad1566 = or i1 %list.idx.neg1564, %list.idx.oob1565
  br i1 %list.idx.bad1566, label %list.idx.fail1567, label %list.idx.ok1568

list.idx.fail1567:                                ; preds = %sub.ov.ok1557
  %153 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1568:                                  ; preds = %sub.ov.ok1557
  %list.data.ptr1569 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1561, i32 0, i32 0
  %list.data1570 = load ptr, ptr %list.data.ptr1569, align 8
  %list.elem.ptr1571 = getelementptr i32, ptr %list.data1570, i64 %sext1560
  %loadtmp1572 = load i32, ptr %list.elem.ptr1571, align 4
  %loadtmp1573 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1574 = load i32, ptr %bi, align 4
  %sext1575 = sext i32 %loadtmp1574 to i64
  store { ptr, i64, i64 } %loadtmp1573, ptr %list.tmp1576, align 8
  %list.idx.len.ptr1577 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1576, i32 0, i32 1
  %list.idx.len1578 = load i64, ptr %list.idx.len.ptr1577, align 8
  %list.idx.neg1579 = icmp slt i64 %sext1575, 0
  %list.idx.oob1580 = icmp sge i64 %sext1575, %list.idx.len1578
  %list.idx.bad1581 = or i1 %list.idx.neg1579, %list.idx.oob1580
  br i1 %list.idx.bad1581, label %list.idx.fail1582, label %list.idx.ok1583

list.idx.fail1582:                                ; preds = %list.idx.ok1568
  %154 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1583:                                  ; preds = %list.idx.ok1568
  %list.data.ptr1584 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1576, i32 0, i32 0
  %list.data1585 = load ptr, ptr %list.data.ptr1584, align 8
  %list.elem.ptr1586 = getelementptr i32, ptr %list.data1585, i64 %sext1575
  %loadtmp1587 = load i32, ptr %list.elem.ptr1586, align 4
  %loadtmp1588 = load i32, ptr %c_pur, align 4
  %loadtmp1589 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp1572, i32 %loadtmp1587, i32 6, i32 %loadtmp1588, i32 %loadtmp1589)
  %loadtmp1590 = load i32, ptr %boss_hp, align 4
  %sle1591 = icmp sle i32 %loadtmp1590, 0
  br i1 %sle1591, label %if.then1592, label %if.end1593

if.then1592:                                      ; preds = %list.idx.ok1583
  %loadtmp1594 = load i32, ptr %kills, align 4
  %add.ov.res1595 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1594, i32 4)
  %add.val1596 = extractvalue { i32, i1 } %add.ov.res1595, 0
  %add.ov.flag1597 = extractvalue { i32, i1 } %add.ov.res1595, 1
  br i1 %add.ov.flag1597, label %add.ov.fail1598, label %add.ov.ok1599

if.end1593:                                       ; preds = %add.ov.ok1639, %list.idx.ok1583
  br label %if.end1537

add.ov.fail1598:                                  ; preds = %if.then1592
  %155 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1599:                                    ; preds = %if.then1592
  store i32 %add.val1596, ptr %kills, align 4
  store i32 18, ptr %shake, align 4
  store i32 12, ptr %flash, align 4
  %loadtmp1600 = load i32, ptr %boss_x, align 4
  %add.ov.res1601 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1600, i32 50)
  %add.val1602 = extractvalue { i32, i1 } %add.ov.res1601, 0
  %add.ov.flag1603 = extractvalue { i32, i1 } %add.ov.res1601, 1
  br i1 %add.ov.flag1603, label %add.ov.fail1604, label %add.ov.ok1605

add.ov.fail1604:                                  ; preds = %add.ov.ok1599
  %156 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1605:                                    ; preds = %add.ov.ok1599
  %loadtmp1606 = load i32, ptr %boss_y, align 4
  %add.ov.res1607 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1606, i32 37)
  %add.val1608 = extractvalue { i32, i1 } %add.ov.res1607, 0
  %add.ov.flag1609 = extractvalue { i32, i1 } %add.ov.res1607, 1
  br i1 %add.ov.flag1609, label %add.ov.fail1610, label %add.ov.ok1611

add.ov.fail1610:                                  ; preds = %add.ov.ok1605
  %157 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1611:                                    ; preds = %add.ov.ok1605
  %loadtmp1612 = load i32, ptr %c_gold, align 4
  %loadtmp1613 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %add.val1602, i32 %add.val1608, i32 45, i32 %loadtmp1612, i32 %loadtmp1613)
  %loadtmp1614 = load i32, ptr %boss_x, align 4
  %add.ov.res1615 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1614, i32 50)
  %add.val1616 = extractvalue { i32, i1 } %add.ov.res1615, 0
  %add.ov.flag1617 = extractvalue { i32, i1 } %add.ov.res1615, 1
  br i1 %add.ov.flag1617, label %add.ov.fail1618, label %add.ov.ok1619

add.ov.fail1618:                                  ; preds = %add.ov.ok1611
  %158 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1619:                                    ; preds = %add.ov.ok1611
  %loadtmp1620 = load i32, ptr %boss_y, align 4
  %add.ov.res1621 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1620, i32 37)
  %add.val1622 = extractvalue { i32, i1 } %add.ov.res1621, 0
  %add.ov.flag1623 = extractvalue { i32, i1 } %add.ov.res1621, 1
  br i1 %add.ov.flag1623, label %add.ov.fail1624, label %add.ov.ok1625

add.ov.fail1624:                                  ; preds = %add.ov.ok1619
  %159 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1625:                                    ; preds = %add.ov.ok1619
  %loadtmp1626 = load i32, ptr %c_red, align 4
  %loadtmp1627 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %add.val1616, i32 %add.val1622, i32 35, i32 %loadtmp1626, i32 %loadtmp1627)
  store i32 1, ptr %pu_on, align 4
  %loadtmp1628 = load i32, ptr %boss_x, align 4
  %add.ov.res1629 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1628, i32 40)
  %add.val1630 = extractvalue { i32, i1 } %add.ov.res1629, 0
  %add.ov.flag1631 = extractvalue { i32, i1 } %add.ov.res1629, 1
  br i1 %add.ov.flag1631, label %add.ov.fail1632, label %add.ov.ok1633

add.ov.fail1632:                                  ; preds = %add.ov.ok1625
  %160 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1633:                                    ; preds = %add.ov.ok1625
  store i32 %add.val1630, ptr %pu_x, align 4
  %loadtmp1634 = load i32, ptr %boss_y, align 4
  %add.ov.res1635 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1634, i32 30)
  %add.val1636 = extractvalue { i32, i1 } %add.ov.res1635, 0
  %add.ov.flag1637 = extractvalue { i32, i1 } %add.ov.res1635, 1
  br i1 %add.ov.flag1637, label %add.ov.fail1638, label %add.ov.ok1639

add.ov.fail1638:                                  ; preds = %add.ov.ok1633
  %161 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1639:                                    ; preds = %add.ov.ok1633
  store i32 %add.val1636, ptr %pu_y, align 4
  store i32 2, ptr %pu_k, align 4
  br label %if.end1593

while.cond1640:                                   ; preds = %add.ov.ok2000, %if.end1537
  %loadtmp1643 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp1644 = load i32, ptr %bi, align 4
  %sext1645 = sext i32 %loadtmp1644 to i64
  store { ptr, i64, i64 } %loadtmp1643, ptr %list.tmp1646, align 8
  %list.idx.len.ptr1647 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1646, i32 0, i32 1
  %list.idx.len1648 = load i64, ptr %list.idx.len.ptr1647, align 8
  %list.idx.neg1649 = icmp slt i64 %sext1645, 0
  %list.idx.oob1650 = icmp sge i64 %sext1645, %list.idx.len1648
  %list.idx.bad1651 = or i1 %list.idx.neg1649, %list.idx.oob1650
  br i1 %list.idx.bad1651, label %list.idx.fail1652, label %list.idx.ok1653

while.body1641:                                   ; preds = %land.end1660
  %loadtmp1665 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp1666 = load i32, ptr %ei, align 4
  %sext1667 = sext i32 %loadtmp1666 to i64
  store { ptr, i64, i64 } %loadtmp1665, ptr %list.tmp1668, align 8
  %list.idx.len.ptr1669 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1668, i32 0, i32 1
  %list.idx.len1670 = load i64, ptr %list.idx.len.ptr1669, align 8
  %list.idx.neg1671 = icmp slt i64 %sext1667, 0
  %list.idx.oob1672 = icmp sge i64 %sext1667, %list.idx.len1670
  %list.idx.bad1673 = or i1 %list.idx.neg1671, %list.idx.oob1672
  br i1 %list.idx.bad1673, label %list.idx.fail1674, label %list.idx.ok1675

while.exit1642:                                   ; preds = %land.end1660
  br label %if.end1487

list.idx.fail1652:                                ; preds = %while.cond1640
  %162 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1653:                                  ; preds = %while.cond1640
  %list.data.ptr1654 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1646, i32 0, i32 0
  %list.data1655 = load ptr, ptr %list.data.ptr1654, align 8
  %list.elem.ptr1656 = getelementptr i32, ptr %list.data1655, i64 %sext1645
  %loadtmp1657 = load i32, ptr %list.elem.ptr1656, align 4
  %eq1658 = icmp eq i32 %loadtmp1657, 1
  br i1 %eq1658, label %land.rhs1659, label %land.end1660

land.rhs1659:                                     ; preds = %list.idx.ok1653
  %loadtmp1661 = load i32, ptr %ei, align 4
  %loadtmp1662 = load i32, ptr %MAX_E, align 4
  %slt1663 = icmp slt i32 %loadtmp1661, %loadtmp1662
  br label %land.end1660

land.end1660:                                     ; preds = %land.rhs1659, %list.idx.ok1653
  %land.val1664 = phi i1 [ false, %list.idx.ok1653 ], [ %slt1663, %land.rhs1659 ]
  br i1 %land.val1664, label %while.body1641, label %while.exit1642

list.idx.fail1674:                                ; preds = %while.body1641
  %163 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1675:                                  ; preds = %while.body1641
  %list.data.ptr1676 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1668, i32 0, i32 0
  %list.data1677 = load ptr, ptr %list.data.ptr1676, align 8
  %list.elem.ptr1678 = getelementptr i32, ptr %list.data1677, i64 %sext1667
  %loadtmp1679 = load i32, ptr %list.elem.ptr1678, align 4
  %sgt1680 = icmp sgt i32 %loadtmp1679, 0
  br i1 %sgt1680, label %land.rhs1681, label %land.end1682

land.rhs1681:                                     ; preds = %list.idx.ok1675
  %loadtmp1683 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1684 = load i32, ptr %bi, align 4
  %sext1685 = sext i32 %loadtmp1684 to i64
  store { ptr, i64, i64 } %loadtmp1683, ptr %list.tmp1686, align 8
  %list.idx.len.ptr1687 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1686, i32 0, i32 1
  %list.idx.len1688 = load i64, ptr %list.idx.len.ptr1687, align 8
  %list.idx.neg1689 = icmp slt i64 %sext1685, 0
  %list.idx.oob1690 = icmp sge i64 %sext1685, %list.idx.len1688
  %list.idx.bad1691 = or i1 %list.idx.neg1689, %list.idx.oob1690
  br i1 %list.idx.bad1691, label %list.idx.fail1692, label %list.idx.ok1693

land.end1682:                                     ; preds = %list.idx.ok1748, %list.idx.ok1675
  %land.val1754 = phi i1 [ false, %list.idx.ok1675 ], [ %calltmp1753, %list.idx.ok1748 ]
  br i1 %land.val1754, label %if.then1755, label %if.end1756

list.idx.fail1692:                                ; preds = %land.rhs1681
  %164 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1693:                                  ; preds = %land.rhs1681
  %list.data.ptr1694 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1686, i32 0, i32 0
  %list.data1695 = load ptr, ptr %list.data.ptr1694, align 8
  %list.elem.ptr1696 = getelementptr i32, ptr %list.data1695, i64 %sext1685
  %loadtmp1697 = load i32, ptr %list.elem.ptr1696, align 4
  %sub.ov.res1698 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1697, i32 5)
  %sub.val1699 = extractvalue { i32, i1 } %sub.ov.res1698, 0
  %sub.ov.flag1700 = extractvalue { i32, i1 } %sub.ov.res1698, 1
  br i1 %sub.ov.flag1700, label %sub.ov.fail1701, label %sub.ov.ok1702

sub.ov.fail1701:                                  ; preds = %list.idx.ok1693
  %165 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1702:                                    ; preds = %list.idx.ok1693
  %loadtmp1703 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1704 = load i32, ptr %bi, align 4
  %sext1705 = sext i32 %loadtmp1704 to i64
  store { ptr, i64, i64 } %loadtmp1703, ptr %list.tmp1706, align 8
  %list.idx.len.ptr1707 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1706, i32 0, i32 1
  %list.idx.len1708 = load i64, ptr %list.idx.len.ptr1707, align 8
  %list.idx.neg1709 = icmp slt i64 %sext1705, 0
  %list.idx.oob1710 = icmp sge i64 %sext1705, %list.idx.len1708
  %list.idx.bad1711 = or i1 %list.idx.neg1709, %list.idx.oob1710
  br i1 %list.idx.bad1711, label %list.idx.fail1712, label %list.idx.ok1713

list.idx.fail1712:                                ; preds = %sub.ov.ok1702
  %166 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1713:                                  ; preds = %sub.ov.ok1702
  %list.data.ptr1714 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1706, i32 0, i32 0
  %list.data1715 = load ptr, ptr %list.data.ptr1714, align 8
  %list.elem.ptr1716 = getelementptr i32, ptr %list.data1715, i64 %sext1705
  %loadtmp1717 = load i32, ptr %list.elem.ptr1716, align 4
  %sub.ov.res1718 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1717, i32 5)
  %sub.val1719 = extractvalue { i32, i1 } %sub.ov.res1718, 0
  %sub.ov.flag1720 = extractvalue { i32, i1 } %sub.ov.res1718, 1
  br i1 %sub.ov.flag1720, label %sub.ov.fail1721, label %sub.ov.ok1722

sub.ov.fail1721:                                  ; preds = %list.idx.ok1713
  %167 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1722:                                    ; preds = %list.idx.ok1713
  %loadtmp1723 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp1724 = load i32, ptr %ei, align 4
  %sext1725 = sext i32 %loadtmp1724 to i64
  store { ptr, i64, i64 } %loadtmp1723, ptr %list.tmp1726, align 8
  %list.idx.len.ptr1727 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1726, i32 0, i32 1
  %list.idx.len1728 = load i64, ptr %list.idx.len.ptr1727, align 8
  %list.idx.neg1729 = icmp slt i64 %sext1725, 0
  %list.idx.oob1730 = icmp sge i64 %sext1725, %list.idx.len1728
  %list.idx.bad1731 = or i1 %list.idx.neg1729, %list.idx.oob1730
  br i1 %list.idx.bad1731, label %list.idx.fail1732, label %list.idx.ok1733

list.idx.fail1732:                                ; preds = %sub.ov.ok1722
  %168 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1733:                                  ; preds = %sub.ov.ok1722
  %list.data.ptr1734 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1726, i32 0, i32 0
  %list.data1735 = load ptr, ptr %list.data.ptr1734, align 8
  %list.elem.ptr1736 = getelementptr i32, ptr %list.data1735, i64 %sext1725
  %loadtmp1737 = load i32, ptr %list.elem.ptr1736, align 4
  %loadtmp1738 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1739 = load i32, ptr %ei, align 4
  %sext1740 = sext i32 %loadtmp1739 to i64
  store { ptr, i64, i64 } %loadtmp1738, ptr %list.tmp1741, align 8
  %list.idx.len.ptr1742 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1741, i32 0, i32 1
  %list.idx.len1743 = load i64, ptr %list.idx.len.ptr1742, align 8
  %list.idx.neg1744 = icmp slt i64 %sext1740, 0
  %list.idx.oob1745 = icmp sge i64 %sext1740, %list.idx.len1743
  %list.idx.bad1746 = or i1 %list.idx.neg1744, %list.idx.oob1745
  br i1 %list.idx.bad1746, label %list.idx.fail1747, label %list.idx.ok1748

list.idx.fail1747:                                ; preds = %list.idx.ok1733
  %169 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1748:                                  ; preds = %list.idx.ok1733
  %list.data.ptr1749 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1741, i32 0, i32 0
  %list.data1750 = load ptr, ptr %list.data.ptr1749, align 8
  %list.elem.ptr1751 = getelementptr i32, ptr %list.data1750, i64 %sext1740
  %loadtmp1752 = load i32, ptr %list.elem.ptr1751, align 4
  %calltmp1753 = call i1 @box_hit(i32 %sub.val1699, i32 %sub.val1719, i32 10, i32 10, i32 %loadtmp1737, i32 %loadtmp1752, i32 32, i32 32)
  br label %land.end1682

if.then1755:                                      ; preds = %land.end1682
  %loadtmp1757 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp1758 = load i32, ptr %bi, align 4
  %sext1759 = sext i32 %loadtmp1758 to i64
  store { ptr, i64, i64 } %loadtmp1757, ptr %list.addr.tmp1760, align 8
  %list.addr.len.ptr1761 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1760, i32 0, i32 1
  %list.addr.len1762 = load i64, ptr %list.addr.len.ptr1761, align 8
  %list.addr.neg1763 = icmp slt i64 %sext1759, 0
  %list.addr.oob1764 = icmp sge i64 %sext1759, %list.addr.len1762
  %list.addr.bad1765 = or i1 %list.addr.neg1763, %list.addr.oob1764
  br i1 %list.addr.bad1765, label %list.addr.fail1766, label %list.addr.ok1767

if.end1756:                                       ; preds = %if.end1854, %land.end1682
  %loadtmp1995 = load i32, ptr %ei, align 4
  %add.ov.res1996 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1995, i32 1)
  %add.val1997 = extractvalue { i32, i1 } %add.ov.res1996, 0
  %add.ov.flag1998 = extractvalue { i32, i1 } %add.ov.res1996, 1
  br i1 %add.ov.flag1998, label %add.ov.fail1999, label %add.ov.ok2000

list.addr.fail1766:                               ; preds = %if.then1755
  %170 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1767:                                 ; preds = %if.then1755
  %list.data.ptr1768 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1760, i32 0, i32 0
  %list.data1769 = load ptr, ptr %list.data.ptr1768, align 8
  %list.elem.ptr1770 = getelementptr i32, ptr %list.data1769, i64 %sext1759
  store i32 0, ptr %list.elem.ptr1770, align 4
  %loadtmp1771 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp1772 = load i32, ptr %ei, align 4
  %sext1773 = sext i32 %loadtmp1772 to i64
  store { ptr, i64, i64 } %loadtmp1771, ptr %list.addr.tmp1774, align 8
  %list.addr.len.ptr1775 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1774, i32 0, i32 1
  %list.addr.len1776 = load i64, ptr %list.addr.len.ptr1775, align 8
  %list.addr.neg1777 = icmp slt i64 %sext1773, 0
  %list.addr.oob1778 = icmp sge i64 %sext1773, %list.addr.len1776
  %list.addr.bad1779 = or i1 %list.addr.neg1777, %list.addr.oob1778
  br i1 %list.addr.bad1779, label %list.addr.fail1780, label %list.addr.ok1781

list.addr.fail1780:                               ; preds = %list.addr.ok1767
  %171 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok1781:                                 ; preds = %list.addr.ok1767
  %list.data.ptr1782 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp1774, i32 0, i32 0
  %list.data1783 = load ptr, ptr %list.data.ptr1782, align 8
  %list.elem.ptr1784 = getelementptr i32, ptr %list.data1783, i64 %sext1773
  %loadtmp1785 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp1786 = load i32, ptr %ei, align 4
  %sext1787 = sext i32 %loadtmp1786 to i64
  store { ptr, i64, i64 } %loadtmp1785, ptr %list.tmp1788, align 8
  %list.idx.len.ptr1789 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1788, i32 0, i32 1
  %list.idx.len1790 = load i64, ptr %list.idx.len.ptr1789, align 8
  %list.idx.neg1791 = icmp slt i64 %sext1787, 0
  %list.idx.oob1792 = icmp sge i64 %sext1787, %list.idx.len1790
  %list.idx.bad1793 = or i1 %list.idx.neg1791, %list.idx.oob1792
  br i1 %list.idx.bad1793, label %list.idx.fail1794, label %list.idx.ok1795

list.idx.fail1794:                                ; preds = %list.addr.ok1781
  %172 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1795:                                  ; preds = %list.addr.ok1781
  %list.data.ptr1796 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1788, i32 0, i32 0
  %list.data1797 = load ptr, ptr %list.data.ptr1796, align 8
  %list.elem.ptr1798 = getelementptr i32, ptr %list.data1797, i64 %sext1787
  %loadtmp1799 = load i32, ptr %list.elem.ptr1798, align 4
  %sub.ov.res1800 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp1799, i32 1)
  %sub.val1801 = extractvalue { i32, i1 } %sub.ov.res1800, 0
  %sub.ov.flag1802 = extractvalue { i32, i1 } %sub.ov.res1800, 1
  br i1 %sub.ov.flag1802, label %sub.ov.fail1803, label %sub.ov.ok1804

sub.ov.fail1803:                                  ; preds = %list.idx.ok1795
  %173 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok1804:                                    ; preds = %list.idx.ok1795
  store i32 %sub.val1801, ptr %list.elem.ptr1784, align 4
  %loadtmp1805 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp1806 = load i32, ptr %bi, align 4
  %sext1807 = sext i32 %loadtmp1806 to i64
  store { ptr, i64, i64 } %loadtmp1805, ptr %list.tmp1808, align 8
  %list.idx.len.ptr1809 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1808, i32 0, i32 1
  %list.idx.len1810 = load i64, ptr %list.idx.len.ptr1809, align 8
  %list.idx.neg1811 = icmp slt i64 %sext1807, 0
  %list.idx.oob1812 = icmp sge i64 %sext1807, %list.idx.len1810
  %list.idx.bad1813 = or i1 %list.idx.neg1811, %list.idx.oob1812
  br i1 %list.idx.bad1813, label %list.idx.fail1814, label %list.idx.ok1815

list.idx.fail1814:                                ; preds = %sub.ov.ok1804
  %174 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1815:                                  ; preds = %sub.ov.ok1804
  %list.data.ptr1816 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1808, i32 0, i32 0
  %list.data1817 = load ptr, ptr %list.data.ptr1816, align 8
  %list.elem.ptr1818 = getelementptr i32, ptr %list.data1817, i64 %sext1807
  %loadtmp1819 = load i32, ptr %list.elem.ptr1818, align 4
  %loadtmp1820 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp1821 = load i32, ptr %bi, align 4
  %sext1822 = sext i32 %loadtmp1821 to i64
  store { ptr, i64, i64 } %loadtmp1820, ptr %list.tmp1823, align 8
  %list.idx.len.ptr1824 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1823, i32 0, i32 1
  %list.idx.len1825 = load i64, ptr %list.idx.len.ptr1824, align 8
  %list.idx.neg1826 = icmp slt i64 %sext1822, 0
  %list.idx.oob1827 = icmp sge i64 %sext1822, %list.idx.len1825
  %list.idx.bad1828 = or i1 %list.idx.neg1826, %list.idx.oob1827
  br i1 %list.idx.bad1828, label %list.idx.fail1829, label %list.idx.ok1830

list.idx.fail1829:                                ; preds = %list.idx.ok1815
  %175 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1830:                                  ; preds = %list.idx.ok1815
  %list.data.ptr1831 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1823, i32 0, i32 0
  %list.data1832 = load ptr, ptr %list.data.ptr1831, align 8
  %list.elem.ptr1833 = getelementptr i32, ptr %list.data1832, i64 %sext1822
  %loadtmp1834 = load i32, ptr %list.elem.ptr1833, align 4
  %loadtmp1835 = load i32, ptr %c_org, align 4
  %loadtmp1836 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp1819, i32 %loadtmp1834, i32 8, i32 %loadtmp1835, i32 %loadtmp1836)
  %loadtmp1837 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp1838 = load i32, ptr %ei, align 4
  %sext1839 = sext i32 %loadtmp1838 to i64
  store { ptr, i64, i64 } %loadtmp1837, ptr %list.tmp1840, align 8
  %list.idx.len.ptr1841 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1840, i32 0, i32 1
  %list.idx.len1842 = load i64, ptr %list.idx.len.ptr1841, align 8
  %list.idx.neg1843 = icmp slt i64 %sext1839, 0
  %list.idx.oob1844 = icmp sge i64 %sext1839, %list.idx.len1842
  %list.idx.bad1845 = or i1 %list.idx.neg1843, %list.idx.oob1844
  br i1 %list.idx.bad1845, label %list.idx.fail1846, label %list.idx.ok1847

list.idx.fail1846:                                ; preds = %list.idx.ok1830
  %176 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1847:                                  ; preds = %list.idx.ok1830
  %list.data.ptr1848 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1840, i32 0, i32 0
  %list.data1849 = load ptr, ptr %list.data.ptr1848, align 8
  %list.elem.ptr1850 = getelementptr i32, ptr %list.data1849, i64 %sext1839
  %loadtmp1851 = load i32, ptr %list.elem.ptr1850, align 4
  %sle1852 = icmp sle i32 %loadtmp1851, 0
  br i1 %sle1852, label %if.then1853, label %if.end1854

if.then1853:                                      ; preds = %list.idx.ok1847
  %loadtmp1855 = load i32, ptr %kills, align 4
  %add.ov.res1856 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1855, i32 1)
  %add.val1857 = extractvalue { i32, i1 } %add.ov.res1856, 0
  %add.ov.flag1858 = extractvalue { i32, i1 } %add.ov.res1856, 1
  br i1 %add.ov.flag1858, label %add.ov.fail1859, label %add.ov.ok1860

if.end1854:                                       ; preds = %if.end1953, %list.idx.ok1847
  br label %if.end1756

add.ov.fail1859:                                  ; preds = %if.then1853
  %177 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1860:                                    ; preds = %if.then1853
  store i32 %add.val1857, ptr %kills, align 4
  store i32 9, ptr %shake, align 4
  %loadtmp1861 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp1862 = load i32, ptr %ei, align 4
  %sext1863 = sext i32 %loadtmp1862 to i64
  store { ptr, i64, i64 } %loadtmp1861, ptr %list.tmp1864, align 8
  %list.idx.len.ptr1865 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1864, i32 0, i32 1
  %list.idx.len1866 = load i64, ptr %list.idx.len.ptr1865, align 8
  %list.idx.neg1867 = icmp slt i64 %sext1863, 0
  %list.idx.oob1868 = icmp sge i64 %sext1863, %list.idx.len1866
  %list.idx.bad1869 = or i1 %list.idx.neg1867, %list.idx.oob1868
  br i1 %list.idx.bad1869, label %list.idx.fail1870, label %list.idx.ok1871

list.idx.fail1870:                                ; preds = %add.ov.ok1860
  %178 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1871:                                  ; preds = %add.ov.ok1860
  %list.data.ptr1872 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1864, i32 0, i32 0
  %list.data1873 = load ptr, ptr %list.data.ptr1872, align 8
  %list.elem.ptr1874 = getelementptr i32, ptr %list.data1873, i64 %sext1863
  %loadtmp1875 = load i32, ptr %list.elem.ptr1874, align 4
  %add.ov.res1876 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1875, i32 16)
  %add.val1877 = extractvalue { i32, i1 } %add.ov.res1876, 0
  %add.ov.flag1878 = extractvalue { i32, i1 } %add.ov.res1876, 1
  br i1 %add.ov.flag1878, label %add.ov.fail1879, label %add.ov.ok1880

add.ov.fail1879:                                  ; preds = %list.idx.ok1871
  %179 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1880:                                    ; preds = %list.idx.ok1871
  %loadtmp1881 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1882 = load i32, ptr %ei, align 4
  %sext1883 = sext i32 %loadtmp1882 to i64
  store { ptr, i64, i64 } %loadtmp1881, ptr %list.tmp1884, align 8
  %list.idx.len.ptr1885 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1884, i32 0, i32 1
  %list.idx.len1886 = load i64, ptr %list.idx.len.ptr1885, align 8
  %list.idx.neg1887 = icmp slt i64 %sext1883, 0
  %list.idx.oob1888 = icmp sge i64 %sext1883, %list.idx.len1886
  %list.idx.bad1889 = or i1 %list.idx.neg1887, %list.idx.oob1888
  br i1 %list.idx.bad1889, label %list.idx.fail1890, label %list.idx.ok1891

list.idx.fail1890:                                ; preds = %add.ov.ok1880
  %180 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1891:                                  ; preds = %add.ov.ok1880
  %list.data.ptr1892 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1884, i32 0, i32 0
  %list.data1893 = load ptr, ptr %list.data.ptr1892, align 8
  %list.elem.ptr1894 = getelementptr i32, ptr %list.data1893, i64 %sext1883
  %loadtmp1895 = load i32, ptr %list.elem.ptr1894, align 4
  %add.ov.res1896 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1895, i32 16)
  %add.val1897 = extractvalue { i32, i1 } %add.ov.res1896, 0
  %add.ov.flag1898 = extractvalue { i32, i1 } %add.ov.res1896, 1
  br i1 %add.ov.flag1898, label %add.ov.fail1899, label %add.ov.ok1900

add.ov.fail1899:                                  ; preds = %list.idx.ok1891
  %181 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1900:                                    ; preds = %list.idx.ok1891
  %loadtmp1901 = load i32, ptr %c_red, align 4
  %loadtmp1902 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %add.val1877, i32 %add.val1897, i32 22, i32 %loadtmp1901, i32 %loadtmp1902)
  %loadtmp1903 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp1904 = load i32, ptr %ei, align 4
  %sext1905 = sext i32 %loadtmp1904 to i64
  store { ptr, i64, i64 } %loadtmp1903, ptr %list.tmp1906, align 8
  %list.idx.len.ptr1907 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1906, i32 0, i32 1
  %list.idx.len1908 = load i64, ptr %list.idx.len.ptr1907, align 8
  %list.idx.neg1909 = icmp slt i64 %sext1905, 0
  %list.idx.oob1910 = icmp sge i64 %sext1905, %list.idx.len1908
  %list.idx.bad1911 = or i1 %list.idx.neg1909, %list.idx.oob1910
  br i1 %list.idx.bad1911, label %list.idx.fail1912, label %list.idx.ok1913

list.idx.fail1912:                                ; preds = %add.ov.ok1900
  %182 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1913:                                  ; preds = %add.ov.ok1900
  %list.data.ptr1914 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1906, i32 0, i32 0
  %list.data1915 = load ptr, ptr %list.data.ptr1914, align 8
  %list.elem.ptr1916 = getelementptr i32, ptr %list.data1915, i64 %sext1905
  %loadtmp1917 = load i32, ptr %list.elem.ptr1916, align 4
  %add.ov.res1918 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1917, i32 16)
  %add.val1919 = extractvalue { i32, i1 } %add.ov.res1918, 0
  %add.ov.flag1920 = extractvalue { i32, i1 } %add.ov.res1918, 1
  br i1 %add.ov.flag1920, label %add.ov.fail1921, label %add.ov.ok1922

add.ov.fail1921:                                  ; preds = %list.idx.ok1913
  %183 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1922:                                    ; preds = %list.idx.ok1913
  %loadtmp1923 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1924 = load i32, ptr %ei, align 4
  %sext1925 = sext i32 %loadtmp1924 to i64
  store { ptr, i64, i64 } %loadtmp1923, ptr %list.tmp1926, align 8
  %list.idx.len.ptr1927 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1926, i32 0, i32 1
  %list.idx.len1928 = load i64, ptr %list.idx.len.ptr1927, align 8
  %list.idx.neg1929 = icmp slt i64 %sext1925, 0
  %list.idx.oob1930 = icmp sge i64 %sext1925, %list.idx.len1928
  %list.idx.bad1931 = or i1 %list.idx.neg1929, %list.idx.oob1930
  br i1 %list.idx.bad1931, label %list.idx.fail1932, label %list.idx.ok1933

list.idx.fail1932:                                ; preds = %add.ov.ok1922
  %184 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1933:                                  ; preds = %add.ov.ok1922
  %list.data.ptr1934 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1926, i32 0, i32 0
  %list.data1935 = load ptr, ptr %list.data.ptr1934, align 8
  %list.elem.ptr1936 = getelementptr i32, ptr %list.data1935, i64 %sext1925
  %loadtmp1937 = load i32, ptr %list.elem.ptr1936, align 4
  %add.ov.res1938 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1937, i32 16)
  %add.val1939 = extractvalue { i32, i1 } %add.ov.res1938, 0
  %add.ov.flag1940 = extractvalue { i32, i1 } %add.ov.res1938, 1
  br i1 %add.ov.flag1940, label %add.ov.fail1941, label %add.ov.ok1942

add.ov.fail1941:                                  ; preds = %list.idx.ok1933
  %185 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1942:                                    ; preds = %list.idx.ok1933
  %loadtmp1943 = load i32, ptr %c_gold, align 4
  %loadtmp1944 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %add.val1919, i32 %add.val1939, i32 10, i32 %loadtmp1943, i32 %loadtmp1944)
  %loadtmp1945 = load i32, ptr %pu_on, align 4
  %eq1946 = icmp eq i32 %loadtmp1945, 0
  br i1 %eq1946, label %land.rhs1947, label %land.end1948

land.rhs1947:                                     ; preds = %add.ov.ok1942
  %calltmp1949 = call i32 @GetRandomValue(i32 0, i32 2)
  %eq1950 = icmp eq i32 %calltmp1949, 0
  br label %land.end1948

land.end1948:                                     ; preds = %land.rhs1947, %add.ov.ok1942
  %land.val1951 = phi i1 [ false, %add.ov.ok1942 ], [ %eq1950, %land.rhs1947 ]
  br i1 %land.val1951, label %if.then1952, label %if.end1953

if.then1952:                                      ; preds = %land.end1948
  store i32 1, ptr %pu_on, align 4
  %loadtmp1954 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp1955 = load i32, ptr %ei, align 4
  %sext1956 = sext i32 %loadtmp1955 to i64
  store { ptr, i64, i64 } %loadtmp1954, ptr %list.tmp1957, align 8
  %list.idx.len.ptr1958 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1957, i32 0, i32 1
  %list.idx.len1959 = load i64, ptr %list.idx.len.ptr1958, align 8
  %list.idx.neg1960 = icmp slt i64 %sext1956, 0
  %list.idx.oob1961 = icmp sge i64 %sext1956, %list.idx.len1959
  %list.idx.bad1962 = or i1 %list.idx.neg1960, %list.idx.oob1961
  br i1 %list.idx.bad1962, label %list.idx.fail1963, label %list.idx.ok1964

if.end1953:                                       ; preds = %add.ov.ok1993, %land.end1948
  br label %if.end1854

list.idx.fail1963:                                ; preds = %if.then1952
  %186 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1964:                                  ; preds = %if.then1952
  %list.data.ptr1965 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1957, i32 0, i32 0
  %list.data1966 = load ptr, ptr %list.data.ptr1965, align 8
  %list.elem.ptr1967 = getelementptr i32, ptr %list.data1966, i64 %sext1956
  %loadtmp1968 = load i32, ptr %list.elem.ptr1967, align 4
  %add.ov.res1969 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1968, i32 6)
  %add.val1970 = extractvalue { i32, i1 } %add.ov.res1969, 0
  %add.ov.flag1971 = extractvalue { i32, i1 } %add.ov.res1969, 1
  br i1 %add.ov.flag1971, label %add.ov.fail1972, label %add.ov.ok1973

add.ov.fail1972:                                  ; preds = %list.idx.ok1964
  %187 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1973:                                    ; preds = %list.idx.ok1964
  store i32 %add.val1970, ptr %pu_x, align 4
  %loadtmp1974 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp1975 = load i32, ptr %ei, align 4
  %sext1976 = sext i32 %loadtmp1975 to i64
  store { ptr, i64, i64 } %loadtmp1974, ptr %list.tmp1977, align 8
  %list.idx.len.ptr1978 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1977, i32 0, i32 1
  %list.idx.len1979 = load i64, ptr %list.idx.len.ptr1978, align 8
  %list.idx.neg1980 = icmp slt i64 %sext1976, 0
  %list.idx.oob1981 = icmp sge i64 %sext1976, %list.idx.len1979
  %list.idx.bad1982 = or i1 %list.idx.neg1980, %list.idx.oob1981
  br i1 %list.idx.bad1982, label %list.idx.fail1983, label %list.idx.ok1984

list.idx.fail1983:                                ; preds = %add.ov.ok1973
  %188 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok1984:                                  ; preds = %add.ov.ok1973
  %list.data.ptr1985 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp1977, i32 0, i32 0
  %list.data1986 = load ptr, ptr %list.data.ptr1985, align 8
  %list.elem.ptr1987 = getelementptr i32, ptr %list.data1986, i64 %sext1976
  %loadtmp1988 = load i32, ptr %list.elem.ptr1987, align 4
  %add.ov.res1989 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp1988, i32 6)
  %add.val1990 = extractvalue { i32, i1 } %add.ov.res1989, 0
  %add.ov.flag1991 = extractvalue { i32, i1 } %add.ov.res1989, 1
  br i1 %add.ov.flag1991, label %add.ov.fail1992, label %add.ov.ok1993

add.ov.fail1992:                                  ; preds = %list.idx.ok1984
  %189 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok1993:                                    ; preds = %list.idx.ok1984
  store i32 %add.val1990, ptr %pu_y, align 4
  %calltmp1994 = call i32 @GetRandomValue(i32 0, i32 3)
  store i32 %calltmp1994, ptr %pu_k, align 4
  br label %if.end1953

add.ov.fail1999:                                  ; preds = %if.end1756
  %190 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2000:                                    ; preds = %if.end1756
  store i32 %add.val1997, ptr %ei, align 4
  br label %while.cond1640

list.idx.fail2010:                                ; preds = %if.else1486
  %191 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2011:                                  ; preds = %if.else1486
  %list.data.ptr2012 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2004, i32 0, i32 0
  %list.data2013 = load ptr, ptr %list.data.ptr2012, align 8
  %list.elem.ptr2014 = getelementptr i32, ptr %list.data2013, i64 %sext2003
  %loadtmp2015 = load i32, ptr %list.elem.ptr2014, align 4
  %eq2016 = icmp eq i32 %loadtmp2015, 1
  br i1 %eq2016, label %land.rhs2017, label %land.end2018

land.rhs2017:                                     ; preds = %list.idx.ok2011
  %loadtmp2019 = load { ptr, i64, i64 }, ptr %bteam, align 8
  %loadtmp2020 = load i32, ptr %bi, align 4
  %sext2021 = sext i32 %loadtmp2020 to i64
  store { ptr, i64, i64 } %loadtmp2019, ptr %list.tmp2022, align 8
  %list.idx.len.ptr2023 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2022, i32 0, i32 1
  %list.idx.len2024 = load i64, ptr %list.idx.len.ptr2023, align 8
  %list.idx.neg2025 = icmp slt i64 %sext2021, 0
  %list.idx.oob2026 = icmp sge i64 %sext2021, %list.idx.len2024
  %list.idx.bad2027 = or i1 %list.idx.neg2025, %list.idx.oob2026
  br i1 %list.idx.bad2027, label %list.idx.fail2028, label %list.idx.ok2029

land.end2018:                                     ; preds = %list.idx.ok2029, %list.idx.ok2011
  %land.val2035 = phi i1 [ false, %list.idx.ok2011 ], [ %eq2034, %list.idx.ok2029 ]
  br i1 %land.val2035, label %if.then2036, label %if.end2037

list.idx.fail2028:                                ; preds = %land.rhs2017
  %192 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2029:                                  ; preds = %land.rhs2017
  %list.data.ptr2030 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2022, i32 0, i32 0
  %list.data2031 = load ptr, ptr %list.data.ptr2030, align 8
  %list.elem.ptr2032 = getelementptr i32, ptr %list.data2031, i64 %sext2021
  %loadtmp2033 = load i32, ptr %list.elem.ptr2032, align 4
  %eq2034 = icmp eq i32 %loadtmp2033, 1
  br label %land.end2018

if.then2036:                                      ; preds = %land.end2018
  %loadtmp2038 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp2039 = load i32, ptr %bi, align 4
  %sext2040 = sext i32 %loadtmp2039 to i64
  store { ptr, i64, i64 } %loadtmp2038, ptr %list.tmp2041, align 8
  %list.idx.len.ptr2042 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2041, i32 0, i32 1
  %list.idx.len2043 = load i64, ptr %list.idx.len.ptr2042, align 8
  %list.idx.neg2044 = icmp slt i64 %sext2040, 0
  %list.idx.oob2045 = icmp sge i64 %sext2040, %list.idx.len2043
  %list.idx.bad2046 = or i1 %list.idx.neg2044, %list.idx.oob2045
  br i1 %list.idx.bad2046, label %list.idx.fail2047, label %list.idx.ok2048

if.end2037:                                       ; preds = %if.end2082, %land.end2018
  br label %if.end1487

list.idx.fail2047:                                ; preds = %if.then2036
  %193 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2048:                                  ; preds = %if.then2036
  %list.data.ptr2049 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2041, i32 0, i32 0
  %list.data2050 = load ptr, ptr %list.data.ptr2049, align 8
  %list.elem.ptr2051 = getelementptr i32, ptr %list.data2050, i64 %sext2040
  %loadtmp2052 = load i32, ptr %list.elem.ptr2051, align 4
  %sub.ov.res2053 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2052, i32 4)
  %sub.val2054 = extractvalue { i32, i1 } %sub.ov.res2053, 0
  %sub.ov.flag2055 = extractvalue { i32, i1 } %sub.ov.res2053, 1
  br i1 %sub.ov.flag2055, label %sub.ov.fail2056, label %sub.ov.ok2057

sub.ov.fail2056:                                  ; preds = %list.idx.ok2048
  %194 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2057:                                    ; preds = %list.idx.ok2048
  %loadtmp2058 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp2059 = load i32, ptr %bi, align 4
  %sext2060 = sext i32 %loadtmp2059 to i64
  store { ptr, i64, i64 } %loadtmp2058, ptr %list.tmp2061, align 8
  %list.idx.len.ptr2062 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2061, i32 0, i32 1
  %list.idx.len2063 = load i64, ptr %list.idx.len.ptr2062, align 8
  %list.idx.neg2064 = icmp slt i64 %sext2060, 0
  %list.idx.oob2065 = icmp sge i64 %sext2060, %list.idx.len2063
  %list.idx.bad2066 = or i1 %list.idx.neg2064, %list.idx.oob2065
  br i1 %list.idx.bad2066, label %list.idx.fail2067, label %list.idx.ok2068

list.idx.fail2067:                                ; preds = %sub.ov.ok2057
  %195 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2068:                                  ; preds = %sub.ov.ok2057
  %list.data.ptr2069 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2061, i32 0, i32 0
  %list.data2070 = load ptr, ptr %list.data.ptr2069, align 8
  %list.elem.ptr2071 = getelementptr i32, ptr %list.data2070, i64 %sext2060
  %loadtmp2072 = load i32, ptr %list.elem.ptr2071, align 4
  %sub.ov.res2073 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2072, i32 4)
  %sub.val2074 = extractvalue { i32, i1 } %sub.ov.res2073, 0
  %sub.ov.flag2075 = extractvalue { i32, i1 } %sub.ov.res2073, 1
  br i1 %sub.ov.flag2075, label %sub.ov.fail2076, label %sub.ov.ok2077

sub.ov.fail2076:                                  ; preds = %list.idx.ok2068
  %196 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2077:                                    ; preds = %list.idx.ok2068
  %loadtmp2078 = load i32, ptr %px, align 4
  %loadtmp2079 = load i32, ptr %py, align 4
  %calltmp2080 = call i1 @box_hit(i32 %sub.val2054, i32 %sub.val2074, i32 8, i32 8, i32 %loadtmp2078, i32 %loadtmp2079, i32 32, i32 32)
  br i1 %calltmp2080, label %if.then2081, label %if.end2082

if.then2081:                                      ; preds = %sub.ov.ok2077
  %loadtmp2083 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp2084 = load i32, ptr %bi, align 4
  %sext2085 = sext i32 %loadtmp2084 to i64
  store { ptr, i64, i64 } %loadtmp2083, ptr %list.addr.tmp2086, align 8
  %list.addr.len.ptr2087 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2086, i32 0, i32 1
  %list.addr.len2088 = load i64, ptr %list.addr.len.ptr2087, align 8
  %list.addr.neg2089 = icmp slt i64 %sext2085, 0
  %list.addr.oob2090 = icmp sge i64 %sext2085, %list.addr.len2088
  %list.addr.bad2091 = or i1 %list.addr.neg2089, %list.addr.oob2090
  br i1 %list.addr.bad2091, label %list.addr.fail2092, label %list.addr.ok2093

if.end2082:                                       ; preds = %if.end2101, %sub.ov.ok2077
  br label %if.end2037

list.addr.fail2092:                               ; preds = %if.then2081
  %197 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok2093:                                 ; preds = %if.then2081
  %list.data.ptr2094 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2086, i32 0, i32 0
  %list.data2095 = load ptr, ptr %list.data.ptr2094, align 8
  %list.elem.ptr2096 = getelementptr i32, ptr %list.data2095, i64 %sext2085
  store i32 0, ptr %list.elem.ptr2096, align 4
  %loadtmp2097 = load i32, ptr %shield, align 4
  %sle2098 = icmp sle i32 %loadtmp2097, 0
  br i1 %sle2098, label %if.then2099, label %if.else2100

if.then2099:                                      ; preds = %list.addr.ok2093
  %loadtmp2102 = load i32, ptr %php, align 4
  %sub.ov.res2103 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2102, i32 12)
  %sub.val2104 = extractvalue { i32, i1 } %sub.ov.res2103, 0
  %sub.ov.flag2105 = extractvalue { i32, i1 } %sub.ov.res2103, 1
  br i1 %sub.ov.flag2105, label %sub.ov.fail2106, label %sub.ov.ok2107

if.else2100:                                      ; preds = %list.addr.ok2093
  %loadtmp2112 = load i32, ptr %pcx, align 4
  %loadtmp2113 = load i32, ptr %pcy, align 4
  %loadtmp2114 = load i32, ptr %c_cyan, align 4
  %loadtmp2115 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp2112, i32 %loadtmp2113, i32 8, i32 %loadtmp2114, i32 %loadtmp2115)
  br label %if.end2101

if.end2101:                                       ; preds = %if.else2100, %sub.ov.ok2107
  br label %if.end2082

sub.ov.fail2106:                                  ; preds = %if.then2099
  %198 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2107:                                    ; preds = %if.then2099
  store i32 %sub.val2104, ptr %php, align 4
  store i32 8, ptr %shake, align 4
  store i32 4, ptr %flash, align 4
  %loadtmp2108 = load i32, ptr %pcx, align 4
  %loadtmp2109 = load i32, ptr %pcy, align 4
  %loadtmp2110 = load i32, ptr %c_red, align 4
  %loadtmp2111 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp2108, i32 %loadtmp2109, i32 12, i32 %loadtmp2110, i32 %loadtmp2111)
  br label %if.end2101

add.ov.fail2120:                                  ; preds = %if.end1250
  %199 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2121:                                    ; preds = %if.end1250
  store i32 %add.val2118, ptr %bi, align 4
  br label %while.cond1227

land.rhs2124:                                     ; preds = %while.exit1229
  %loadtmp2126 = load i32, ptr %px, align 4
  %loadtmp2127 = load i32, ptr %py, align 4
  %loadtmp2128 = load i32, ptr %pu_x, align 4
  %loadtmp2129 = load i32, ptr %pu_y, align 4
  %calltmp2130 = call i1 @box_hit(i32 %loadtmp2126, i32 %loadtmp2127, i32 32, i32 32, i32 %loadtmp2128, i32 %loadtmp2129, i32 22, i32 22)
  br label %land.end2125

land.end2125:                                     ; preds = %land.rhs2124, %while.exit1229
  %land.val2131 = phi i1 [ false, %while.exit1229 ], [ %calltmp2130, %land.rhs2124 ]
  br i1 %land.val2131, label %if.then2132, label %if.end2133

if.then2132:                                      ; preds = %land.end2125
  store i32 0, ptr %pu_on, align 4
  %loadtmp2134 = load i32, ptr %pu_k, align 4
  %eq2135 = icmp eq i32 %loadtmp2134, 0
  br i1 %eq2135, label %if.then2136, label %if.else2137

if.end2133:                                       ; preds = %if.end2138, %land.end2125
  store i32 0, ptr %pi, align 4
  br label %while.cond2235

if.then2136:                                      ; preds = %if.then2132
  %loadtmp2139 = load i32, ptr %php, align 4
  %add.ov.res2140 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2139, i32 35)
  %add.val2141 = extractvalue { i32, i1 } %add.ov.res2140, 0
  %add.ov.flag2142 = extractvalue { i32, i1 } %add.ov.res2140, 1
  br i1 %add.ov.flag2142, label %add.ov.fail2143, label %add.ov.ok2144

if.else2137:                                      ; preds = %if.then2132
  %loadtmp2150 = load i32, ptr %pu_k, align 4
  %eq2151 = icmp eq i32 %loadtmp2150, 1
  br i1 %eq2151, label %if.then2152, label %if.else2153

if.end2138:                                       ; preds = %if.end2154, %add.ov.ok2144
  br label %if.end2133

add.ov.fail2143:                                  ; preds = %if.then2136
  %200 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2144:                                    ; preds = %if.then2136
  %calltmp2145 = call i32 @clamp_i(i32 %add.val2141, i32 0, i32 100)
  store i32 %calltmp2145, ptr %php, align 4
  %loadtmp2146 = load i32, ptr %pcx, align 4
  %loadtmp2147 = load i32, ptr %pcy, align 4
  %loadtmp2148 = load i32, ptr %c_grn, align 4
  %loadtmp2149 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp2146, i32 %loadtmp2147, i32 18, i32 %loadtmp2148, i32 %loadtmp2149)
  br label %if.end2138

if.then2152:                                      ; preds = %if.else2137
  store i32 260, ptr %shield, align 4
  %loadtmp2155 = load i32, ptr %pcx, align 4
  %loadtmp2156 = load i32, ptr %pcy, align 4
  %loadtmp2157 = load i32, ptr %c_cyan, align 4
  %loadtmp2158 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp2155, i32 %loadtmp2156, i32 18, i32 %loadtmp2157, i32 %loadtmp2158)
  br label %if.end2154

if.else2153:                                      ; preds = %if.else2137
  %loadtmp2159 = load i32, ptr %pu_k, align 4
  %eq2160 = icmp eq i32 %loadtmp2159, 2
  br i1 %eq2160, label %if.then2161, label %if.else2162

if.end2154:                                       ; preds = %if.end2163, %if.then2152
  br label %if.end2138

if.then2161:                                      ; preds = %if.else2153
  store i32 420, ptr %triple, align 4
  %loadtmp2164 = load i32, ptr %pcx, align 4
  %loadtmp2165 = load i32, ptr %pcy, align 4
  %loadtmp2166 = load i32, ptr %c_gold, align 4
  %loadtmp2167 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp2164, i32 %loadtmp2165, i32 18, i32 %loadtmp2166, i32 %loadtmp2167)
  br label %if.end2163

if.else2162:                                      ; preds = %if.else2153
  store i32 0, ptr %bi, align 4
  br label %while.cond2168

if.end2163:                                       ; preds = %while.exit2170, %if.then2161
  br label %if.end2154

while.cond2168:                                   ; preds = %add.ov.ok2230, %if.else2162
  %loadtmp2171 = load i32, ptr %bi, align 4
  %loadtmp2172 = load i32, ptr %MAX_B, align 4
  %slt2173 = icmp slt i32 %loadtmp2171, %loadtmp2172
  br i1 %slt2173, label %while.body2169, label %while.exit2170

while.body2169:                                   ; preds = %while.cond2168
  %loadtmp2174 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp2175 = load i32, ptr %bi, align 4
  %sext2176 = sext i32 %loadtmp2175 to i64
  store { ptr, i64, i64 } %loadtmp2174, ptr %list.tmp2177, align 8
  %list.idx.len.ptr2178 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2177, i32 0, i32 1
  %list.idx.len2179 = load i64, ptr %list.idx.len.ptr2178, align 8
  %list.idx.neg2180 = icmp slt i64 %sext2176, 0
  %list.idx.oob2181 = icmp sge i64 %sext2176, %list.idx.len2179
  %list.idx.bad2182 = or i1 %list.idx.neg2180, %list.idx.oob2181
  br i1 %list.idx.bad2182, label %list.idx.fail2183, label %list.idx.ok2184

while.exit2170:                                   ; preds = %while.cond2168
  store i32 12, ptr %shake, align 4
  store i32 10, ptr %flash, align 4
  %loadtmp2231 = load i32, ptr %pcx, align 4
  %loadtmp2232 = load i32, ptr %pcy, align 4
  %loadtmp2233 = load i32, ptr %c_pur, align 4
  %loadtmp2234 = load i32, ptr %MAX_P, align 4
  call void @spawn_fx(ptr %ppx, ptr %ppy, ptr %pvx, ptr %pvy, ptr %plife, ptr %pcol, i32 %loadtmp2231, i32 %loadtmp2232, i32 40, i32 %loadtmp2233, i32 %loadtmp2234)
  br label %if.end2163

list.idx.fail2183:                                ; preds = %while.body2169
  %201 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2184:                                  ; preds = %while.body2169
  %list.data.ptr2185 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2177, i32 0, i32 0
  %list.data2186 = load ptr, ptr %list.data.ptr2185, align 8
  %list.elem.ptr2187 = getelementptr i32, ptr %list.data2186, i64 %sext2176
  %loadtmp2188 = load i32, ptr %list.elem.ptr2187, align 4
  %eq2189 = icmp eq i32 %loadtmp2188, 1
  br i1 %eq2189, label %land.rhs2190, label %land.end2191

land.rhs2190:                                     ; preds = %list.idx.ok2184
  %loadtmp2192 = load { ptr, i64, i64 }, ptr %bteam, align 8
  %loadtmp2193 = load i32, ptr %bi, align 4
  %sext2194 = sext i32 %loadtmp2193 to i64
  store { ptr, i64, i64 } %loadtmp2192, ptr %list.tmp2195, align 8
  %list.idx.len.ptr2196 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2195, i32 0, i32 1
  %list.idx.len2197 = load i64, ptr %list.idx.len.ptr2196, align 8
  %list.idx.neg2198 = icmp slt i64 %sext2194, 0
  %list.idx.oob2199 = icmp sge i64 %sext2194, %list.idx.len2197
  %list.idx.bad2200 = or i1 %list.idx.neg2198, %list.idx.oob2199
  br i1 %list.idx.bad2200, label %list.idx.fail2201, label %list.idx.ok2202

land.end2191:                                     ; preds = %list.idx.ok2202, %list.idx.ok2184
  %land.val2208 = phi i1 [ false, %list.idx.ok2184 ], [ %eq2207, %list.idx.ok2202 ]
  br i1 %land.val2208, label %if.then2209, label %if.end2210

list.idx.fail2201:                                ; preds = %land.rhs2190
  %202 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2202:                                  ; preds = %land.rhs2190
  %list.data.ptr2203 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2195, i32 0, i32 0
  %list.data2204 = load ptr, ptr %list.data.ptr2203, align 8
  %list.elem.ptr2205 = getelementptr i32, ptr %list.data2204, i64 %sext2194
  %loadtmp2206 = load i32, ptr %list.elem.ptr2205, align 4
  %eq2207 = icmp eq i32 %loadtmp2206, 1
  br label %land.end2191

if.then2209:                                      ; preds = %land.end2191
  %loadtmp2211 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp2212 = load i32, ptr %bi, align 4
  %sext2213 = sext i32 %loadtmp2212 to i64
  store { ptr, i64, i64 } %loadtmp2211, ptr %list.addr.tmp2214, align 8
  %list.addr.len.ptr2215 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2214, i32 0, i32 1
  %list.addr.len2216 = load i64, ptr %list.addr.len.ptr2215, align 8
  %list.addr.neg2217 = icmp slt i64 %sext2213, 0
  %list.addr.oob2218 = icmp sge i64 %sext2213, %list.addr.len2216
  %list.addr.bad2219 = or i1 %list.addr.neg2217, %list.addr.oob2218
  br i1 %list.addr.bad2219, label %list.addr.fail2220, label %list.addr.ok2221

if.end2210:                                       ; preds = %list.addr.ok2221, %land.end2191
  %loadtmp2225 = load i32, ptr %bi, align 4
  %add.ov.res2226 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2225, i32 1)
  %add.val2227 = extractvalue { i32, i1 } %add.ov.res2226, 0
  %add.ov.flag2228 = extractvalue { i32, i1 } %add.ov.res2226, 1
  br i1 %add.ov.flag2228, label %add.ov.fail2229, label %add.ov.ok2230

list.addr.fail2220:                               ; preds = %if.then2209
  %203 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok2221:                                 ; preds = %if.then2209
  %list.data.ptr2222 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2214, i32 0, i32 0
  %list.data2223 = load ptr, ptr %list.data.ptr2222, align 8
  %list.elem.ptr2224 = getelementptr i32, ptr %list.data2223, i64 %sext2213
  store i32 0, ptr %list.elem.ptr2224, align 4
  br label %if.end2210

add.ov.fail2229:                                  ; preds = %if.end2210
  %204 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2230:                                    ; preds = %if.end2210
  store i32 %add.val2227, ptr %bi, align 4
  br label %while.cond2168

while.cond2235:                                   ; preds = %add.ov.ok2396, %if.end2133
  %loadtmp2238 = load i32, ptr %pi, align 4
  %loadtmp2239 = load i32, ptr %MAX_P, align 4
  %slt2240 = icmp slt i32 %loadtmp2238, %loadtmp2239
  br i1 %slt2240, label %while.body2236, label %while.exit2237

while.body2236:                                   ; preds = %while.cond2235
  %loadtmp2241 = load { ptr, i64, i64 }, ptr %plife, align 8
  %loadtmp2242 = load i32, ptr %pi, align 4
  %sext2243 = sext i32 %loadtmp2242 to i64
  store { ptr, i64, i64 } %loadtmp2241, ptr %list.tmp2244, align 8
  %list.idx.len.ptr2245 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2244, i32 0, i32 1
  %list.idx.len2246 = load i64, ptr %list.idx.len.ptr2245, align 8
  %list.idx.neg2247 = icmp slt i64 %sext2243, 0
  %list.idx.oob2248 = icmp sge i64 %sext2243, %list.idx.len2246
  %list.idx.bad2249 = or i1 %list.idx.neg2247, %list.idx.oob2248
  br i1 %list.idx.bad2249, label %list.idx.fail2250, label %list.idx.ok2251

while.exit2237:                                   ; preds = %while.cond2235
  %loadtmp2397 = load i32, ptr %php, align 4
  %sle2398 = icmp sle i32 %loadtmp2397, 0
  br i1 %sle2398, label %if.then2399, label %if.end2400

list.idx.fail2250:                                ; preds = %while.body2236
  %205 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2251:                                  ; preds = %while.body2236
  %list.data.ptr2252 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2244, i32 0, i32 0
  %list.data2253 = load ptr, ptr %list.data.ptr2252, align 8
  %list.elem.ptr2254 = getelementptr i32, ptr %list.data2253, i64 %sext2243
  %loadtmp2255 = load i32, ptr %list.elem.ptr2254, align 4
  %sgt2256 = icmp sgt i32 %loadtmp2255, 0
  br i1 %sgt2256, label %if.then2257, label %if.end2258

if.then2257:                                      ; preds = %list.idx.ok2251
  %loadtmp2259 = load { ptr, i64, i64 }, ptr %ppx, align 8
  %loadtmp2260 = load i32, ptr %pi, align 4
  %sext2261 = sext i32 %loadtmp2260 to i64
  store { ptr, i64, i64 } %loadtmp2259, ptr %list.addr.tmp2262, align 8
  %list.addr.len.ptr2263 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2262, i32 0, i32 1
  %list.addr.len2264 = load i64, ptr %list.addr.len.ptr2263, align 8
  %list.addr.neg2265 = icmp slt i64 %sext2261, 0
  %list.addr.oob2266 = icmp sge i64 %sext2261, %list.addr.len2264
  %list.addr.bad2267 = or i1 %list.addr.neg2265, %list.addr.oob2266
  br i1 %list.addr.bad2267, label %list.addr.fail2268, label %list.addr.ok2269

if.end2258:                                       ; preds = %sub.ov.ok2390, %list.idx.ok2251
  %loadtmp2391 = load i32, ptr %pi, align 4
  %add.ov.res2392 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2391, i32 1)
  %add.val2393 = extractvalue { i32, i1 } %add.ov.res2392, 0
  %add.ov.flag2394 = extractvalue { i32, i1 } %add.ov.res2392, 1
  br i1 %add.ov.flag2394, label %add.ov.fail2395, label %add.ov.ok2396

list.addr.fail2268:                               ; preds = %if.then2257
  %206 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok2269:                                 ; preds = %if.then2257
  %list.data.ptr2270 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2262, i32 0, i32 0
  %list.data2271 = load ptr, ptr %list.data.ptr2270, align 8
  %list.elem.ptr2272 = getelementptr i32, ptr %list.data2271, i64 %sext2261
  %loadtmp2273 = load { ptr, i64, i64 }, ptr %ppx, align 8
  %loadtmp2274 = load i32, ptr %pi, align 4
  %sext2275 = sext i32 %loadtmp2274 to i64
  store { ptr, i64, i64 } %loadtmp2273, ptr %list.tmp2276, align 8
  %list.idx.len.ptr2277 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2276, i32 0, i32 1
  %list.idx.len2278 = load i64, ptr %list.idx.len.ptr2277, align 8
  %list.idx.neg2279 = icmp slt i64 %sext2275, 0
  %list.idx.oob2280 = icmp sge i64 %sext2275, %list.idx.len2278
  %list.idx.bad2281 = or i1 %list.idx.neg2279, %list.idx.oob2280
  br i1 %list.idx.bad2281, label %list.idx.fail2282, label %list.idx.ok2283

list.idx.fail2282:                                ; preds = %list.addr.ok2269
  %207 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2283:                                  ; preds = %list.addr.ok2269
  %list.data.ptr2284 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2276, i32 0, i32 0
  %list.data2285 = load ptr, ptr %list.data.ptr2284, align 8
  %list.elem.ptr2286 = getelementptr i32, ptr %list.data2285, i64 %sext2275
  %loadtmp2287 = load i32, ptr %list.elem.ptr2286, align 4
  %loadtmp2288 = load { ptr, i64, i64 }, ptr %pvx, align 8
  %loadtmp2289 = load i32, ptr %pi, align 4
  %sext2290 = sext i32 %loadtmp2289 to i64
  store { ptr, i64, i64 } %loadtmp2288, ptr %list.tmp2291, align 8
  %list.idx.len.ptr2292 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2291, i32 0, i32 1
  %list.idx.len2293 = load i64, ptr %list.idx.len.ptr2292, align 8
  %list.idx.neg2294 = icmp slt i64 %sext2290, 0
  %list.idx.oob2295 = icmp sge i64 %sext2290, %list.idx.len2293
  %list.idx.bad2296 = or i1 %list.idx.neg2294, %list.idx.oob2295
  br i1 %list.idx.bad2296, label %list.idx.fail2297, label %list.idx.ok2298

list.idx.fail2297:                                ; preds = %list.idx.ok2283
  %208 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2298:                                  ; preds = %list.idx.ok2283
  %list.data.ptr2299 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2291, i32 0, i32 0
  %list.data2300 = load ptr, ptr %list.data.ptr2299, align 8
  %list.elem.ptr2301 = getelementptr i32, ptr %list.data2300, i64 %sext2290
  %loadtmp2302 = load i32, ptr %list.elem.ptr2301, align 4
  %add.ov.res2303 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2287, i32 %loadtmp2302)
  %add.val2304 = extractvalue { i32, i1 } %add.ov.res2303, 0
  %add.ov.flag2305 = extractvalue { i32, i1 } %add.ov.res2303, 1
  br i1 %add.ov.flag2305, label %add.ov.fail2306, label %add.ov.ok2307

add.ov.fail2306:                                  ; preds = %list.idx.ok2298
  %209 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2307:                                    ; preds = %list.idx.ok2298
  store i32 %add.val2304, ptr %list.elem.ptr2272, align 4
  %loadtmp2308 = load { ptr, i64, i64 }, ptr %ppy, align 8
  %loadtmp2309 = load i32, ptr %pi, align 4
  %sext2310 = sext i32 %loadtmp2309 to i64
  store { ptr, i64, i64 } %loadtmp2308, ptr %list.addr.tmp2311, align 8
  %list.addr.len.ptr2312 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2311, i32 0, i32 1
  %list.addr.len2313 = load i64, ptr %list.addr.len.ptr2312, align 8
  %list.addr.neg2314 = icmp slt i64 %sext2310, 0
  %list.addr.oob2315 = icmp sge i64 %sext2310, %list.addr.len2313
  %list.addr.bad2316 = or i1 %list.addr.neg2314, %list.addr.oob2315
  br i1 %list.addr.bad2316, label %list.addr.fail2317, label %list.addr.ok2318

list.addr.fail2317:                               ; preds = %add.ov.ok2307
  %210 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok2318:                                 ; preds = %add.ov.ok2307
  %list.data.ptr2319 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2311, i32 0, i32 0
  %list.data2320 = load ptr, ptr %list.data.ptr2319, align 8
  %list.elem.ptr2321 = getelementptr i32, ptr %list.data2320, i64 %sext2310
  %loadtmp2322 = load { ptr, i64, i64 }, ptr %ppy, align 8
  %loadtmp2323 = load i32, ptr %pi, align 4
  %sext2324 = sext i32 %loadtmp2323 to i64
  store { ptr, i64, i64 } %loadtmp2322, ptr %list.tmp2325, align 8
  %list.idx.len.ptr2326 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2325, i32 0, i32 1
  %list.idx.len2327 = load i64, ptr %list.idx.len.ptr2326, align 8
  %list.idx.neg2328 = icmp slt i64 %sext2324, 0
  %list.idx.oob2329 = icmp sge i64 %sext2324, %list.idx.len2327
  %list.idx.bad2330 = or i1 %list.idx.neg2328, %list.idx.oob2329
  br i1 %list.idx.bad2330, label %list.idx.fail2331, label %list.idx.ok2332

list.idx.fail2331:                                ; preds = %list.addr.ok2318
  %211 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2332:                                  ; preds = %list.addr.ok2318
  %list.data.ptr2333 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2325, i32 0, i32 0
  %list.data2334 = load ptr, ptr %list.data.ptr2333, align 8
  %list.elem.ptr2335 = getelementptr i32, ptr %list.data2334, i64 %sext2324
  %loadtmp2336 = load i32, ptr %list.elem.ptr2335, align 4
  %loadtmp2337 = load { ptr, i64, i64 }, ptr %pvy, align 8
  %loadtmp2338 = load i32, ptr %pi, align 4
  %sext2339 = sext i32 %loadtmp2338 to i64
  store { ptr, i64, i64 } %loadtmp2337, ptr %list.tmp2340, align 8
  %list.idx.len.ptr2341 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2340, i32 0, i32 1
  %list.idx.len2342 = load i64, ptr %list.idx.len.ptr2341, align 8
  %list.idx.neg2343 = icmp slt i64 %sext2339, 0
  %list.idx.oob2344 = icmp sge i64 %sext2339, %list.idx.len2342
  %list.idx.bad2345 = or i1 %list.idx.neg2343, %list.idx.oob2344
  br i1 %list.idx.bad2345, label %list.idx.fail2346, label %list.idx.ok2347

list.idx.fail2346:                                ; preds = %list.idx.ok2332
  %212 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2347:                                  ; preds = %list.idx.ok2332
  %list.data.ptr2348 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2340, i32 0, i32 0
  %list.data2349 = load ptr, ptr %list.data.ptr2348, align 8
  %list.elem.ptr2350 = getelementptr i32, ptr %list.data2349, i64 %sext2339
  %loadtmp2351 = load i32, ptr %list.elem.ptr2350, align 4
  %add.ov.res2352 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2336, i32 %loadtmp2351)
  %add.val2353 = extractvalue { i32, i1 } %add.ov.res2352, 0
  %add.ov.flag2354 = extractvalue { i32, i1 } %add.ov.res2352, 1
  br i1 %add.ov.flag2354, label %add.ov.fail2355, label %add.ov.ok2356

add.ov.fail2355:                                  ; preds = %list.idx.ok2347
  %213 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2356:                                    ; preds = %list.idx.ok2347
  store i32 %add.val2353, ptr %list.elem.ptr2321, align 4
  %loadtmp2357 = load { ptr, i64, i64 }, ptr %plife, align 8
  %loadtmp2358 = load i32, ptr %pi, align 4
  %sext2359 = sext i32 %loadtmp2358 to i64
  store { ptr, i64, i64 } %loadtmp2357, ptr %list.addr.tmp2360, align 8
  %list.addr.len.ptr2361 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2360, i32 0, i32 1
  %list.addr.len2362 = load i64, ptr %list.addr.len.ptr2361, align 8
  %list.addr.neg2363 = icmp slt i64 %sext2359, 0
  %list.addr.oob2364 = icmp sge i64 %sext2359, %list.addr.len2362
  %list.addr.bad2365 = or i1 %list.addr.neg2363, %list.addr.oob2364
  br i1 %list.addr.bad2365, label %list.addr.fail2366, label %list.addr.ok2367

list.addr.fail2366:                               ; preds = %add.ov.ok2356
  %214 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.addr.ok2367:                                 ; preds = %add.ov.ok2356
  %list.data.ptr2368 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.addr.tmp2360, i32 0, i32 0
  %list.data2369 = load ptr, ptr %list.data.ptr2368, align 8
  %list.elem.ptr2370 = getelementptr i32, ptr %list.data2369, i64 %sext2359
  %loadtmp2371 = load { ptr, i64, i64 }, ptr %plife, align 8
  %loadtmp2372 = load i32, ptr %pi, align 4
  %sext2373 = sext i32 %loadtmp2372 to i64
  store { ptr, i64, i64 } %loadtmp2371, ptr %list.tmp2374, align 8
  %list.idx.len.ptr2375 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2374, i32 0, i32 1
  %list.idx.len2376 = load i64, ptr %list.idx.len.ptr2375, align 8
  %list.idx.neg2377 = icmp slt i64 %sext2373, 0
  %list.idx.oob2378 = icmp sge i64 %sext2373, %list.idx.len2376
  %list.idx.bad2379 = or i1 %list.idx.neg2377, %list.idx.oob2378
  br i1 %list.idx.bad2379, label %list.idx.fail2380, label %list.idx.ok2381

list.idx.fail2380:                                ; preds = %list.addr.ok2367
  %215 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2381:                                  ; preds = %list.addr.ok2367
  %list.data.ptr2382 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2374, i32 0, i32 0
  %list.data2383 = load ptr, ptr %list.data.ptr2382, align 8
  %list.elem.ptr2384 = getelementptr i32, ptr %list.data2383, i64 %sext2373
  %loadtmp2385 = load i32, ptr %list.elem.ptr2384, align 4
  %sub.ov.res2386 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2385, i32 1)
  %sub.val2387 = extractvalue { i32, i1 } %sub.ov.res2386, 0
  %sub.ov.flag2388 = extractvalue { i32, i1 } %sub.ov.res2386, 1
  br i1 %sub.ov.flag2388, label %sub.ov.fail2389, label %sub.ov.ok2390

sub.ov.fail2389:                                  ; preds = %list.idx.ok2381
  %216 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2390:                                    ; preds = %list.idx.ok2381
  store i32 %sub.val2387, ptr %list.elem.ptr2370, align 4
  br label %if.end2258

add.ov.fail2395:                                  ; preds = %if.end2258
  %217 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2396:                                    ; preds = %if.end2258
  store i32 %add.val2393, ptr %pi, align 4
  br label %while.cond2235

if.then2399:                                      ; preds = %while.exit2237
  store i32 0, ptr %php, align 4
  store i32 3, ptr %state, align 4
  br label %if.end2400

if.end2400:                                       ; preds = %if.then2399, %while.exit2237
  br label %if.end306

if.then2403:                                      ; preds = %if.else305
  %calltmp2406 = call i1 @IsKeyPressed(i32 80)
  br i1 %calltmp2406, label %lor.end2408, label %lor.rhs2407

if.else2404:                                      ; preds = %if.else305
  %loadtmp2413 = load i32, ptr %state, align 4
  %eq2414 = icmp eq i32 %loadtmp2413, 3
  br i1 %eq2414, label %if.then2415, label %if.end2416

if.end2405:                                       ; preds = %if.end2416, %if.end2412
  br label %if.end306

lor.rhs2407:                                      ; preds = %if.then2403
  %calltmp2409 = call i1 @IsKeyPressed(i32 257)
  br label %lor.end2408

lor.end2408:                                      ; preds = %lor.rhs2407, %if.then2403
  %lor.val2410 = phi i1 [ true, %if.then2403 ], [ %calltmp2409, %lor.rhs2407 ]
  br i1 %lor.val2410, label %if.then2411, label %if.end2412

if.then2411:                                      ; preds = %lor.end2408
  store i32 1, ptr %state, align 4
  br label %if.end2412

if.end2412:                                       ; preds = %if.then2411, %lor.end2408
  br label %if.end2405

if.then2415:                                      ; preds = %if.else2404
  %calltmp2417 = call i1 @IsKeyPressed(i32 82)
  br i1 %calltmp2417, label %lor.end2419, label %lor.rhs2418

if.end2416:                                       ; preds = %if.end2427, %if.else2404
  br label %if.end2405

lor.rhs2418:                                      ; preds = %if.then2415
  %calltmp2420 = call i1 @IsKeyPressed(i32 257)
  br label %lor.end2419

lor.end2419:                                      ; preds = %lor.rhs2418, %if.then2415
  %lor.val2421 = phi i1 [ true, %if.then2415 ], [ %calltmp2420, %lor.rhs2418 ]
  br i1 %lor.val2421, label %lor.end2423, label %lor.rhs2422

lor.rhs2422:                                      ; preds = %lor.end2419
  %calltmp2424 = call i1 @IsKeyPressed(i32 32)
  br label %lor.end2423

lor.end2423:                                      ; preds = %lor.rhs2422, %lor.end2419
  %lor.val2425 = phi i1 [ true, %lor.end2419 ], [ %calltmp2424, %lor.rhs2422 ]
  br i1 %lor.val2425, label %if.then2426, label %if.end2427

if.then2426:                                      ; preds = %lor.end2423
  store i32 0, ptr %state, align 4
  br label %if.end2427

if.end2427:                                       ; preds = %if.then2426, %lor.end2423
  br label %if.end2416

if.then2430:                                      ; preds = %if.end188
  %loadtmp2432 = load i32, ptr %shake, align 4
  %sub.ov.res2433 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 0, i32 %loadtmp2432)
  %sub.val2434 = extractvalue { i32, i1 } %sub.ov.res2433, 0
  %sub.ov.flag2435 = extractvalue { i32, i1 } %sub.ov.res2433, 1
  br i1 %sub.ov.flag2435, label %sub.ov.fail2436, label %sub.ov.ok2437

if.end2431:                                       ; preds = %sub.ov.ok2445, %if.end188
  call void @BeginDrawing()
  %loadtmp2448 = load i32, ptr %flash, align 4
  %sgt2449 = icmp sgt i32 %loadtmp2448, 0
  br i1 %sgt2449, label %if.then2450, label %if.else2451

sub.ov.fail2436:                                  ; preds = %if.then2430
  %218 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2437:                                    ; preds = %if.then2430
  %loadtmp2438 = load i32, ptr %shake, align 4
  %calltmp2439 = call i32 @GetRandomValue(i32 %sub.val2434, i32 %loadtmp2438)
  store i32 %calltmp2439, ptr %sx, align 4
  %loadtmp2440 = load i32, ptr %shake, align 4
  %sub.ov.res2441 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 0, i32 %loadtmp2440)
  %sub.val2442 = extractvalue { i32, i1 } %sub.ov.res2441, 0
  %sub.ov.flag2443 = extractvalue { i32, i1 } %sub.ov.res2441, 1
  br i1 %sub.ov.flag2443, label %sub.ov.fail2444, label %sub.ov.ok2445

sub.ov.fail2444:                                  ; preds = %sub.ov.ok2437
  %219 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2445:                                    ; preds = %sub.ov.ok2437
  %loadtmp2446 = load i32, ptr %shake, align 4
  %calltmp2447 = call i32 @GetRandomValue(i32 %sub.val2442, i32 %loadtmp2446)
  store i32 %calltmp2447, ptr %sy, align 4
  br label %if.end2431

if.then2450:                                      ; preds = %if.end2431
  %calltmp2453 = call i32 @rgba(i32 38, i32 22, i32 46, i32 255)
  call void @ClearBackground(i32 %calltmp2453)
  br label %if.end2452

if.else2451:                                      ; preds = %if.end2431
  %loadtmp2454 = load i32, ptr %c_bg, align 4
  call void @ClearBackground(i32 %loadtmp2454)
  br label %if.end2452

if.end2452:                                       ; preds = %if.else2451, %if.then2450
  store i32 0, ptr %si, align 4
  br label %while.cond2455

while.cond2455:                                   ; preds = %add.ov.ok2539, %if.end2452
  %loadtmp2458 = load i32, ptr %si, align 4
  %loadtmp2459 = load i32, ptr %MAX_S, align 4
  %slt2460 = icmp slt i32 %loadtmp2458, %loadtmp2459
  br i1 %slt2460, label %while.body2456, label %while.exit2457

while.body2456:                                   ; preds = %while.cond2455
  %loadtmp2461 = load { ptr, i64, i64 }, ptr %sx_l, align 8
  %loadtmp2462 = load i32, ptr %si, align 4
  %sext2463 = sext i32 %loadtmp2462 to i64
  store { ptr, i64, i64 } %loadtmp2461, ptr %list.tmp2464, align 8
  %list.idx.len.ptr2465 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2464, i32 0, i32 1
  %list.idx.len2466 = load i64, ptr %list.idx.len.ptr2465, align 8
  %list.idx.neg2467 = icmp slt i64 %sext2463, 0
  %list.idx.oob2468 = icmp sge i64 %sext2463, %list.idx.len2466
  %list.idx.bad2469 = or i1 %list.idx.neg2467, %list.idx.oob2468
  br i1 %list.idx.bad2469, label %list.idx.fail2470, label %list.idx.ok2471

while.exit2457:                                   ; preds = %while.cond2455
  store i32 0, ptr %gx, align 4
  br label %while.cond2540

list.idx.fail2470:                                ; preds = %while.body2456
  %220 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2471:                                  ; preds = %while.body2456
  %list.data.ptr2472 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2464, i32 0, i32 0
  %list.data2473 = load ptr, ptr %list.data.ptr2472, align 8
  %list.elem.ptr2474 = getelementptr i32, ptr %list.data2473, i64 %sext2463
  %loadtmp2475 = load i32, ptr %list.elem.ptr2474, align 4
  %loadtmp2476 = load i32, ptr %sx, align 4
  %add.ov.res2477 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2475, i32 %loadtmp2476)
  %add.val2478 = extractvalue { i32, i1 } %add.ov.res2477, 0
  %add.ov.flag2479 = extractvalue { i32, i1 } %add.ov.res2477, 1
  br i1 %add.ov.flag2479, label %add.ov.fail2480, label %add.ov.ok2481

add.ov.fail2480:                                  ; preds = %list.idx.ok2471
  %221 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2481:                                    ; preds = %list.idx.ok2471
  %loadtmp2482 = load { ptr, i64, i64 }, ptr %sy_l, align 8
  %loadtmp2483 = load i32, ptr %si, align 4
  %sext2484 = sext i32 %loadtmp2483 to i64
  store { ptr, i64, i64 } %loadtmp2482, ptr %list.tmp2485, align 8
  %list.idx.len.ptr2486 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2485, i32 0, i32 1
  %list.idx.len2487 = load i64, ptr %list.idx.len.ptr2486, align 8
  %list.idx.neg2488 = icmp slt i64 %sext2484, 0
  %list.idx.oob2489 = icmp sge i64 %sext2484, %list.idx.len2487
  %list.idx.bad2490 = or i1 %list.idx.neg2488, %list.idx.oob2489
  br i1 %list.idx.bad2490, label %list.idx.fail2491, label %list.idx.ok2492

list.idx.fail2491:                                ; preds = %add.ov.ok2481
  %222 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2492:                                  ; preds = %add.ov.ok2481
  %list.data.ptr2493 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2485, i32 0, i32 0
  %list.data2494 = load ptr, ptr %list.data.ptr2493, align 8
  %list.elem.ptr2495 = getelementptr i32, ptr %list.data2494, i64 %sext2484
  %loadtmp2496 = load i32, ptr %list.elem.ptr2495, align 4
  %loadtmp2497 = load i32, ptr %sy, align 4
  %add.ov.res2498 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2496, i32 %loadtmp2497)
  %add.val2499 = extractvalue { i32, i1 } %add.ov.res2498, 0
  %add.ov.flag2500 = extractvalue { i32, i1 } %add.ov.res2498, 1
  br i1 %add.ov.flag2500, label %add.ov.fail2501, label %add.ov.ok2502

add.ov.fail2501:                                  ; preds = %list.idx.ok2492
  %223 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2502:                                    ; preds = %list.idx.ok2492
  %loadtmp2503 = load { ptr, i64, i64 }, ptr %ss_l, align 8
  %loadtmp2504 = load i32, ptr %si, align 4
  %sext2505 = sext i32 %loadtmp2504 to i64
  store { ptr, i64, i64 } %loadtmp2503, ptr %list.tmp2506, align 8
  %list.idx.len.ptr2507 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2506, i32 0, i32 1
  %list.idx.len2508 = load i64, ptr %list.idx.len.ptr2507, align 8
  %list.idx.neg2509 = icmp slt i64 %sext2505, 0
  %list.idx.oob2510 = icmp sge i64 %sext2505, %list.idx.len2508
  %list.idx.bad2511 = or i1 %list.idx.neg2509, %list.idx.oob2510
  br i1 %list.idx.bad2511, label %list.idx.fail2512, label %list.idx.ok2513

list.idx.fail2512:                                ; preds = %add.ov.ok2502
  %224 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2513:                                  ; preds = %add.ov.ok2502
  %list.data.ptr2514 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2506, i32 0, i32 0
  %list.data2515 = load ptr, ptr %list.data.ptr2514, align 8
  %list.elem.ptr2516 = getelementptr i32, ptr %list.data2515, i64 %sext2505
  %loadtmp2517 = load i32, ptr %list.elem.ptr2516, align 4
  %loadtmp2518 = load { ptr, i64, i64 }, ptr %ss_l, align 8
  %loadtmp2519 = load i32, ptr %si, align 4
  %sext2520 = sext i32 %loadtmp2519 to i64
  store { ptr, i64, i64 } %loadtmp2518, ptr %list.tmp2521, align 8
  %list.idx.len.ptr2522 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2521, i32 0, i32 1
  %list.idx.len2523 = load i64, ptr %list.idx.len.ptr2522, align 8
  %list.idx.neg2524 = icmp slt i64 %sext2520, 0
  %list.idx.oob2525 = icmp sge i64 %sext2520, %list.idx.len2523
  %list.idx.bad2526 = or i1 %list.idx.neg2524, %list.idx.oob2525
  br i1 %list.idx.bad2526, label %list.idx.fail2527, label %list.idx.ok2528

list.idx.fail2527:                                ; preds = %list.idx.ok2513
  %225 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2528:                                  ; preds = %list.idx.ok2513
  %list.data.ptr2529 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2521, i32 0, i32 0
  %list.data2530 = load ptr, ptr %list.data.ptr2529, align 8
  %list.elem.ptr2531 = getelementptr i32, ptr %list.data2530, i64 %sext2520
  %loadtmp2532 = load i32, ptr %list.elem.ptr2531, align 4
  %loadtmp2533 = load i32, ptr %c_dim, align 4
  call void @DrawRectangle(i32 %add.val2478, i32 %add.val2499, i32 %loadtmp2517, i32 %loadtmp2532, i32 %loadtmp2533)
  %loadtmp2534 = load i32, ptr %si, align 4
  %add.ov.res2535 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2534, i32 1)
  %add.val2536 = extractvalue { i32, i1 } %add.ov.res2535, 0
  %add.ov.flag2537 = extractvalue { i32, i1 } %add.ov.res2535, 1
  br i1 %add.ov.flag2537, label %add.ov.fail2538, label %add.ov.ok2539

add.ov.fail2538:                                  ; preds = %list.idx.ok2528
  %226 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2539:                                    ; preds = %list.idx.ok2528
  store i32 %add.val2536, ptr %si, align 4
  br label %while.cond2455

while.cond2540:                                   ; preds = %add.ov.ok2567, %while.exit2457
  %loadtmp2543 = load i32, ptr %gx, align 4
  %loadtmp2544 = load i32, ptr %W, align 4
  %slt2545 = icmp slt i32 %loadtmp2543, %loadtmp2544
  br i1 %slt2545, label %while.body2541, label %while.exit2542

while.body2541:                                   ; preds = %while.cond2540
  %loadtmp2546 = load i32, ptr %gx, align 4
  %loadtmp2547 = load i32, ptr %sx, align 4
  %add.ov.res2548 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2546, i32 %loadtmp2547)
  %add.val2549 = extractvalue { i32, i1 } %add.ov.res2548, 0
  %add.ov.flag2550 = extractvalue { i32, i1 } %add.ov.res2548, 1
  br i1 %add.ov.flag2550, label %add.ov.fail2551, label %add.ov.ok2552

while.exit2542:                                   ; preds = %while.cond2540
  %loadtmp2568 = load i32, ptr %pu_on, align 4
  %eq2569 = icmp eq i32 %loadtmp2568, 1
  br i1 %eq2569, label %if.then2570, label %if.end2571

add.ov.fail2551:                                  ; preds = %while.body2541
  %227 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2552:                                    ; preds = %while.body2541
  %loadtmp2553 = load i32, ptr %gx, align 4
  %loadtmp2554 = load i32, ptr %sx, align 4
  %add.ov.res2555 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2553, i32 %loadtmp2554)
  %add.val2556 = extractvalue { i32, i1 } %add.ov.res2555, 0
  %add.ov.flag2557 = extractvalue { i32, i1 } %add.ov.res2555, 1
  br i1 %add.ov.flag2557, label %add.ov.fail2558, label %add.ov.ok2559

add.ov.fail2558:                                  ; preds = %add.ov.ok2552
  %228 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2559:                                    ; preds = %add.ov.ok2552
  %loadtmp2560 = load i32, ptr %H, align 4
  %loadtmp2561 = load i32, ptr %c_grid, align 4
  call void @DrawLine(i32 %add.val2549, i32 60, i32 %add.val2556, i32 %loadtmp2560, i32 %loadtmp2561)
  %loadtmp2562 = load i32, ptr %gx, align 4
  %add.ov.res2563 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2562, i32 64)
  %add.val2564 = extractvalue { i32, i1 } %add.ov.res2563, 0
  %add.ov.flag2565 = extractvalue { i32, i1 } %add.ov.res2563, 1
  br i1 %add.ov.flag2565, label %add.ov.fail2566, label %add.ov.ok2567

add.ov.fail2566:                                  ; preds = %add.ov.ok2559
  %229 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2567:                                    ; preds = %add.ov.ok2559
  store i32 %add.val2564, ptr %gx, align 4
  br label %while.cond2540

if.then2570:                                      ; preds = %while.exit2542
  %loadtmp2572 = load i32, ptr %pu_k, align 4
  %eq2573 = icmp eq i32 %loadtmp2572, 0
  br i1 %eq2573, label %if.then2574, label %if.else2575

if.end2571:                                       ; preds = %if.end2576, %while.exit2542
  %loadtmp2767 = load i32, ptr %boss_hp, align 4
  %sgt2768 = icmp sgt i32 %loadtmp2767, 0
  br i1 %sgt2768, label %if.then2769, label %if.end2770

if.then2574:                                      ; preds = %if.then2570
  %loadtmp2577 = load i32, ptr %pu_x, align 4
  %loadtmp2578 = load i32, ptr %sx, align 4
  %add.ov.res2579 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2577, i32 %loadtmp2578)
  %add.val2580 = extractvalue { i32, i1 } %add.ov.res2579, 0
  %add.ov.flag2581 = extractvalue { i32, i1 } %add.ov.res2579, 1
  br i1 %add.ov.flag2581, label %add.ov.fail2582, label %add.ov.ok2583

if.else2575:                                      ; preds = %if.then2570
  %loadtmp2617 = load i32, ptr %pu_k, align 4
  %eq2618 = icmp eq i32 %loadtmp2617, 1
  br i1 %eq2618, label %if.then2619, label %if.else2620

if.end2576:                                       ; preds = %if.end2621, %add.ov.ok2615
  br label %if.end2571

add.ov.fail2582:                                  ; preds = %if.then2574
  %230 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2583:                                    ; preds = %if.then2574
  %loadtmp2584 = load i32, ptr %pu_y, align 4
  %loadtmp2585 = load i32, ptr %sy, align 4
  %add.ov.res2586 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2584, i32 %loadtmp2585)
  %add.val2587 = extractvalue { i32, i1 } %add.ov.res2586, 0
  %add.ov.flag2588 = extractvalue { i32, i1 } %add.ov.res2586, 1
  br i1 %add.ov.flag2588, label %add.ov.fail2589, label %add.ov.ok2590

add.ov.fail2589:                                  ; preds = %add.ov.ok2583
  %231 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2590:                                    ; preds = %add.ov.ok2583
  %loadtmp2591 = load i32, ptr %c_grn, align 4
  call void @DrawRectangle(i32 %add.val2580, i32 %add.val2587, i32 22, i32 22, i32 %loadtmp2591)
  %loadtmp2592 = load i32, ptr %pu_x, align 4
  %add.ov.res2593 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2592, i32 6)
  %add.val2594 = extractvalue { i32, i1 } %add.ov.res2593, 0
  %add.ov.flag2595 = extractvalue { i32, i1 } %add.ov.res2593, 1
  br i1 %add.ov.flag2595, label %add.ov.fail2596, label %add.ov.ok2597

add.ov.fail2596:                                  ; preds = %add.ov.ok2590
  %232 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2597:                                    ; preds = %add.ov.ok2590
  %loadtmp2598 = load i32, ptr %sx, align 4
  %add.ov.res2599 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2594, i32 %loadtmp2598)
  %add.val2600 = extractvalue { i32, i1 } %add.ov.res2599, 0
  %add.ov.flag2601 = extractvalue { i32, i1 } %add.ov.res2599, 1
  br i1 %add.ov.flag2601, label %add.ov.fail2602, label %add.ov.ok2603

add.ov.fail2602:                                  ; preds = %add.ov.ok2597
  %233 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2603:                                    ; preds = %add.ov.ok2597
  %loadtmp2604 = load i32, ptr %pu_y, align 4
  %add.ov.res2605 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2604, i32 1)
  %add.val2606 = extractvalue { i32, i1 } %add.ov.res2605, 0
  %add.ov.flag2607 = extractvalue { i32, i1 } %add.ov.res2605, 1
  br i1 %add.ov.flag2607, label %add.ov.fail2608, label %add.ov.ok2609

add.ov.fail2608:                                  ; preds = %add.ov.ok2603
  %234 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2609:                                    ; preds = %add.ov.ok2603
  %loadtmp2610 = load i32, ptr %sy, align 4
  %add.ov.res2611 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2606, i32 %loadtmp2610)
  %add.val2612 = extractvalue { i32, i1 } %add.ov.res2611, 0
  %add.ov.flag2613 = extractvalue { i32, i1 } %add.ov.res2611, 1
  br i1 %add.ov.flag2613, label %add.ov.fail2614, label %add.ov.ok2615

add.ov.fail2614:                                  ; preds = %add.ov.ok2609
  %235 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2615:                                    ; preds = %add.ov.ok2609
  %loadtmp2616 = load i32, ptr %c_hud, align 4
  call void @DrawText(ptr @gstr.7, i32 %add.val2600, i32 %add.val2612, i32 20, i32 %loadtmp2616)
  br label %if.end2576

if.then2619:                                      ; preds = %if.else2575
  %loadtmp2622 = load i32, ptr %pu_x, align 4
  %add.ov.res2623 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2622, i32 11)
  %add.val2624 = extractvalue { i32, i1 } %add.ov.res2623, 0
  %add.ov.flag2625 = extractvalue { i32, i1 } %add.ov.res2623, 1
  br i1 %add.ov.flag2625, label %add.ov.fail2626, label %add.ov.ok2627

if.else2620:                                      ; preds = %if.else2575
  %loadtmp2672 = load i32, ptr %pu_k, align 4
  %eq2673 = icmp eq i32 %loadtmp2672, 2
  br i1 %eq2673, label %if.then2674, label %if.else2675

if.end2621:                                       ; preds = %if.end2676, %add.ov.ok2670
  br label %if.end2576

add.ov.fail2626:                                  ; preds = %if.then2619
  %236 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2627:                                    ; preds = %if.then2619
  %loadtmp2628 = load i32, ptr %sx, align 4
  %add.ov.res2629 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2624, i32 %loadtmp2628)
  %add.val2630 = extractvalue { i32, i1 } %add.ov.res2629, 0
  %add.ov.flag2631 = extractvalue { i32, i1 } %add.ov.res2629, 1
  br i1 %add.ov.flag2631, label %add.ov.fail2632, label %add.ov.ok2633

add.ov.fail2632:                                  ; preds = %add.ov.ok2627
  %237 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2633:                                    ; preds = %add.ov.ok2627
  %loadtmp2634 = load i32, ptr %pu_y, align 4
  %add.ov.res2635 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2634, i32 11)
  %add.val2636 = extractvalue { i32, i1 } %add.ov.res2635, 0
  %add.ov.flag2637 = extractvalue { i32, i1 } %add.ov.res2635, 1
  br i1 %add.ov.flag2637, label %add.ov.fail2638, label %add.ov.ok2639

add.ov.fail2638:                                  ; preds = %add.ov.ok2633
  %238 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2639:                                    ; preds = %add.ov.ok2633
  %loadtmp2640 = load i32, ptr %sy, align 4
  %add.ov.res2641 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2636, i32 %loadtmp2640)
  %add.val2642 = extractvalue { i32, i1 } %add.ov.res2641, 0
  %add.ov.flag2643 = extractvalue { i32, i1 } %add.ov.res2641, 1
  br i1 %add.ov.flag2643, label %add.ov.fail2644, label %add.ov.ok2645

add.ov.fail2644:                                  ; preds = %add.ov.ok2639
  %239 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2645:                                    ; preds = %add.ov.ok2639
  %loadtmp2646 = load i32, ptr %c_cyan, align 4
  call void @DrawCircle(i32 %add.val2630, i32 %add.val2642, float 1.200000e+01, i32 %loadtmp2646)
  %loadtmp2647 = load i32, ptr %pu_x, align 4
  %add.ov.res2648 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2647, i32 6)
  %add.val2649 = extractvalue { i32, i1 } %add.ov.res2648, 0
  %add.ov.flag2650 = extractvalue { i32, i1 } %add.ov.res2648, 1
  br i1 %add.ov.flag2650, label %add.ov.fail2651, label %add.ov.ok2652

add.ov.fail2651:                                  ; preds = %add.ov.ok2645
  %240 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2652:                                    ; preds = %add.ov.ok2645
  %loadtmp2653 = load i32, ptr %sx, align 4
  %add.ov.res2654 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2649, i32 %loadtmp2653)
  %add.val2655 = extractvalue { i32, i1 } %add.ov.res2654, 0
  %add.ov.flag2656 = extractvalue { i32, i1 } %add.ov.res2654, 1
  br i1 %add.ov.flag2656, label %add.ov.fail2657, label %add.ov.ok2658

add.ov.fail2657:                                  ; preds = %add.ov.ok2652
  %241 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2658:                                    ; preds = %add.ov.ok2652
  %loadtmp2659 = load i32, ptr %pu_y, align 4
  %add.ov.res2660 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2659, i32 3)
  %add.val2661 = extractvalue { i32, i1 } %add.ov.res2660, 0
  %add.ov.flag2662 = extractvalue { i32, i1 } %add.ov.res2660, 1
  br i1 %add.ov.flag2662, label %add.ov.fail2663, label %add.ov.ok2664

add.ov.fail2663:                                  ; preds = %add.ov.ok2658
  %242 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2664:                                    ; preds = %add.ov.ok2658
  %loadtmp2665 = load i32, ptr %sy, align 4
  %add.ov.res2666 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2661, i32 %loadtmp2665)
  %add.val2667 = extractvalue { i32, i1 } %add.ov.res2666, 0
  %add.ov.flag2668 = extractvalue { i32, i1 } %add.ov.res2666, 1
  br i1 %add.ov.flag2668, label %add.ov.fail2669, label %add.ov.ok2670

add.ov.fail2669:                                  ; preds = %add.ov.ok2664
  %243 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2670:                                    ; preds = %add.ov.ok2664
  %loadtmp2671 = load i32, ptr %c_hud, align 4
  call void @DrawText(ptr @gstr.8, i32 %add.val2655, i32 %add.val2667, i32 16, i32 %loadtmp2671)
  br label %if.end2621

if.then2674:                                      ; preds = %if.else2620
  %loadtmp2677 = load i32, ptr %pu_x, align 4
  %loadtmp2678 = load i32, ptr %sx, align 4
  %add.ov.res2679 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2677, i32 %loadtmp2678)
  %add.val2680 = extractvalue { i32, i1 } %add.ov.res2679, 0
  %add.ov.flag2681 = extractvalue { i32, i1 } %add.ov.res2679, 1
  br i1 %add.ov.flag2681, label %add.ov.fail2682, label %add.ov.ok2683

if.else2675:                                      ; preds = %if.else2620
  %loadtmp2717 = load i32, ptr %pu_x, align 4
  %add.ov.res2718 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2717, i32 11)
  %add.val2719 = extractvalue { i32, i1 } %add.ov.res2718, 0
  %add.ov.flag2720 = extractvalue { i32, i1 } %add.ov.res2718, 1
  br i1 %add.ov.flag2720, label %add.ov.fail2721, label %add.ov.ok2722

if.end2676:                                       ; preds = %add.ov.ok2765, %add.ov.ok2715
  br label %if.end2621

add.ov.fail2682:                                  ; preds = %if.then2674
  %244 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2683:                                    ; preds = %if.then2674
  %loadtmp2684 = load i32, ptr %pu_y, align 4
  %loadtmp2685 = load i32, ptr %sy, align 4
  %add.ov.res2686 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2684, i32 %loadtmp2685)
  %add.val2687 = extractvalue { i32, i1 } %add.ov.res2686, 0
  %add.ov.flag2688 = extractvalue { i32, i1 } %add.ov.res2686, 1
  br i1 %add.ov.flag2688, label %add.ov.fail2689, label %add.ov.ok2690

add.ov.fail2689:                                  ; preds = %add.ov.ok2683
  %245 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2690:                                    ; preds = %add.ov.ok2683
  %loadtmp2691 = load i32, ptr %c_gold, align 4
  call void @DrawRectangle(i32 %add.val2680, i32 %add.val2687, i32 22, i32 22, i32 %loadtmp2691)
  %loadtmp2692 = load i32, ptr %pu_x, align 4
  %add.ov.res2693 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2692, i32 6)
  %add.val2694 = extractvalue { i32, i1 } %add.ov.res2693, 0
  %add.ov.flag2695 = extractvalue { i32, i1 } %add.ov.res2693, 1
  br i1 %add.ov.flag2695, label %add.ov.fail2696, label %add.ov.ok2697

add.ov.fail2696:                                  ; preds = %add.ov.ok2690
  %246 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2697:                                    ; preds = %add.ov.ok2690
  %loadtmp2698 = load i32, ptr %sx, align 4
  %add.ov.res2699 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2694, i32 %loadtmp2698)
  %add.val2700 = extractvalue { i32, i1 } %add.ov.res2699, 0
  %add.ov.flag2701 = extractvalue { i32, i1 } %add.ov.res2699, 1
  br i1 %add.ov.flag2701, label %add.ov.fail2702, label %add.ov.ok2703

add.ov.fail2702:                                  ; preds = %add.ov.ok2697
  %247 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2703:                                    ; preds = %add.ov.ok2697
  %loadtmp2704 = load i32, ptr %pu_y, align 4
  %add.ov.res2705 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2704, i32 2)
  %add.val2706 = extractvalue { i32, i1 } %add.ov.res2705, 0
  %add.ov.flag2707 = extractvalue { i32, i1 } %add.ov.res2705, 1
  br i1 %add.ov.flag2707, label %add.ov.fail2708, label %add.ov.ok2709

add.ov.fail2708:                                  ; preds = %add.ov.ok2703
  %248 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2709:                                    ; preds = %add.ov.ok2703
  %loadtmp2710 = load i32, ptr %sy, align 4
  %add.ov.res2711 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2706, i32 %loadtmp2710)
  %add.val2712 = extractvalue { i32, i1 } %add.ov.res2711, 0
  %add.ov.flag2713 = extractvalue { i32, i1 } %add.ov.res2711, 1
  br i1 %add.ov.flag2713, label %add.ov.fail2714, label %add.ov.ok2715

add.ov.fail2714:                                  ; preds = %add.ov.ok2709
  %249 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2715:                                    ; preds = %add.ov.ok2709
  %loadtmp2716 = load i32, ptr %c_hud, align 4
  call void @DrawText(ptr @gstr.9, i32 %add.val2700, i32 %add.val2712, i32 18, i32 %loadtmp2716)
  br label %if.end2676

add.ov.fail2721:                                  ; preds = %if.else2675
  %250 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2722:                                    ; preds = %if.else2675
  %loadtmp2723 = load i32, ptr %sx, align 4
  %add.ov.res2724 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2719, i32 %loadtmp2723)
  %add.val2725 = extractvalue { i32, i1 } %add.ov.res2724, 0
  %add.ov.flag2726 = extractvalue { i32, i1 } %add.ov.res2724, 1
  br i1 %add.ov.flag2726, label %add.ov.fail2727, label %add.ov.ok2728

add.ov.fail2727:                                  ; preds = %add.ov.ok2722
  %251 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2728:                                    ; preds = %add.ov.ok2722
  %loadtmp2729 = load i32, ptr %pu_y, align 4
  %add.ov.res2730 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2729, i32 11)
  %add.val2731 = extractvalue { i32, i1 } %add.ov.res2730, 0
  %add.ov.flag2732 = extractvalue { i32, i1 } %add.ov.res2730, 1
  br i1 %add.ov.flag2732, label %add.ov.fail2733, label %add.ov.ok2734

add.ov.fail2733:                                  ; preds = %add.ov.ok2728
  %252 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2734:                                    ; preds = %add.ov.ok2728
  %loadtmp2735 = load i32, ptr %sy, align 4
  %add.ov.res2736 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2731, i32 %loadtmp2735)
  %add.val2737 = extractvalue { i32, i1 } %add.ov.res2736, 0
  %add.ov.flag2738 = extractvalue { i32, i1 } %add.ov.res2736, 1
  br i1 %add.ov.flag2738, label %add.ov.fail2739, label %add.ov.ok2740

add.ov.fail2739:                                  ; preds = %add.ov.ok2734
  %253 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2740:                                    ; preds = %add.ov.ok2734
  %loadtmp2741 = load i32, ptr %c_pur, align 4
  call void @DrawCircle(i32 %add.val2725, i32 %add.val2737, float 1.200000e+01, i32 %loadtmp2741)
  %loadtmp2742 = load i32, ptr %pu_x, align 4
  %add.ov.res2743 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2742, i32 6)
  %add.val2744 = extractvalue { i32, i1 } %add.ov.res2743, 0
  %add.ov.flag2745 = extractvalue { i32, i1 } %add.ov.res2743, 1
  br i1 %add.ov.flag2745, label %add.ov.fail2746, label %add.ov.ok2747

add.ov.fail2746:                                  ; preds = %add.ov.ok2740
  %254 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2747:                                    ; preds = %add.ov.ok2740
  %loadtmp2748 = load i32, ptr %sx, align 4
  %add.ov.res2749 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2744, i32 %loadtmp2748)
  %add.val2750 = extractvalue { i32, i1 } %add.ov.res2749, 0
  %add.ov.flag2751 = extractvalue { i32, i1 } %add.ov.res2749, 1
  br i1 %add.ov.flag2751, label %add.ov.fail2752, label %add.ov.ok2753

add.ov.fail2752:                                  ; preds = %add.ov.ok2747
  %255 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2753:                                    ; preds = %add.ov.ok2747
  %loadtmp2754 = load i32, ptr %pu_y, align 4
  %add.ov.res2755 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2754, i32 3)
  %add.val2756 = extractvalue { i32, i1 } %add.ov.res2755, 0
  %add.ov.flag2757 = extractvalue { i32, i1 } %add.ov.res2755, 1
  br i1 %add.ov.flag2757, label %add.ov.fail2758, label %add.ov.ok2759

add.ov.fail2758:                                  ; preds = %add.ov.ok2753
  %256 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2759:                                    ; preds = %add.ov.ok2753
  %loadtmp2760 = load i32, ptr %sy, align 4
  %add.ov.res2761 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2756, i32 %loadtmp2760)
  %add.val2762 = extractvalue { i32, i1 } %add.ov.res2761, 0
  %add.ov.flag2763 = extractvalue { i32, i1 } %add.ov.res2761, 1
  br i1 %add.ov.flag2763, label %add.ov.fail2764, label %add.ov.ok2765

add.ov.fail2764:                                  ; preds = %add.ov.ok2759
  %257 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2765:                                    ; preds = %add.ov.ok2759
  %loadtmp2766 = load i32, ptr %c_white, align 4
  call void @DrawText(ptr @gstr.10, i32 %add.val2750, i32 %add.val2762, i32 16, i32 %loadtmp2766)
  br label %if.end2676

if.then2769:                                      ; preds = %if.end2571
  %loadtmp2771 = load i32, ptr %boss_x, align 4
  %loadtmp2772 = load i32, ptr %sx, align 4
  %add.ov.res2773 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2771, i32 %loadtmp2772)
  %add.val2774 = extractvalue { i32, i1 } %add.ov.res2773, 0
  %add.ov.flag2775 = extractvalue { i32, i1 } %add.ov.res2773, 1
  br i1 %add.ov.flag2775, label %add.ov.fail2776, label %add.ov.ok2777

if.end2770:                                       ; preds = %sub.ov.ok2914, %if.end2571
  store i32 0, ptr %de, align 4
  br label %while.cond2916

add.ov.fail2776:                                  ; preds = %if.then2769
  %258 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2777:                                    ; preds = %if.then2769
  %loadtmp2778 = load i32, ptr %boss_y, align 4
  %loadtmp2779 = load i32, ptr %sy, align 4
  %add.ov.res2780 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2778, i32 %loadtmp2779)
  %add.val2781 = extractvalue { i32, i1 } %add.ov.res2780, 0
  %add.ov.flag2782 = extractvalue { i32, i1 } %add.ov.res2780, 1
  br i1 %add.ov.flag2782, label %add.ov.fail2783, label %add.ov.ok2784

add.ov.fail2783:                                  ; preds = %add.ov.ok2777
  %259 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2784:                                    ; preds = %add.ov.ok2777
  %loadtmp2785 = load i32, ptr %c_pur, align 4
  call void @DrawRectangle(i32 %add.val2774, i32 %add.val2781, i32 100, i32 74, i32 %loadtmp2785)
  %loadtmp2786 = load i32, ptr %boss_x, align 4
  %add.ov.res2787 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2786, i32 12)
  %add.val2788 = extractvalue { i32, i1 } %add.ov.res2787, 0
  %add.ov.flag2789 = extractvalue { i32, i1 } %add.ov.res2787, 1
  br i1 %add.ov.flag2789, label %add.ov.fail2790, label %add.ov.ok2791

add.ov.fail2790:                                  ; preds = %add.ov.ok2784
  %260 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2791:                                    ; preds = %add.ov.ok2784
  %loadtmp2792 = load i32, ptr %sx, align 4
  %add.ov.res2793 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2788, i32 %loadtmp2792)
  %add.val2794 = extractvalue { i32, i1 } %add.ov.res2793, 0
  %add.ov.flag2795 = extractvalue { i32, i1 } %add.ov.res2793, 1
  br i1 %add.ov.flag2795, label %add.ov.fail2796, label %add.ov.ok2797

add.ov.fail2796:                                  ; preds = %add.ov.ok2791
  %261 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2797:                                    ; preds = %add.ov.ok2791
  %loadtmp2798 = load i32, ptr %boss_y, align 4
  %add.ov.res2799 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2798, i32 12)
  %add.val2800 = extractvalue { i32, i1 } %add.ov.res2799, 0
  %add.ov.flag2801 = extractvalue { i32, i1 } %add.ov.res2799, 1
  br i1 %add.ov.flag2801, label %add.ov.fail2802, label %add.ov.ok2803

add.ov.fail2802:                                  ; preds = %add.ov.ok2797
  %262 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2803:                                    ; preds = %add.ov.ok2797
  %loadtmp2804 = load i32, ptr %sy, align 4
  %add.ov.res2805 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2800, i32 %loadtmp2804)
  %add.val2806 = extractvalue { i32, i1 } %add.ov.res2805, 0
  %add.ov.flag2807 = extractvalue { i32, i1 } %add.ov.res2805, 1
  br i1 %add.ov.flag2807, label %add.ov.fail2808, label %add.ov.ok2809

add.ov.fail2808:                                  ; preds = %add.ov.ok2803
  %263 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2809:                                    ; preds = %add.ov.ok2803
  %loadtmp2810 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 %add.val2794, i32 %add.val2806, i32 76, i32 50, i32 %loadtmp2810)
  %loadtmp2811 = load i32, ptr %boss_x, align 4
  %add.ov.res2812 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2811, i32 50)
  %add.val2813 = extractvalue { i32, i1 } %add.ov.res2812, 0
  %add.ov.flag2814 = extractvalue { i32, i1 } %add.ov.res2812, 1
  br i1 %add.ov.flag2814, label %add.ov.fail2815, label %add.ov.ok2816

add.ov.fail2815:                                  ; preds = %add.ov.ok2809
  %264 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2816:                                    ; preds = %add.ov.ok2809
  %loadtmp2817 = load i32, ptr %sx, align 4
  %add.ov.res2818 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2813, i32 %loadtmp2817)
  %add.val2819 = extractvalue { i32, i1 } %add.ov.res2818, 0
  %add.ov.flag2820 = extractvalue { i32, i1 } %add.ov.res2818, 1
  br i1 %add.ov.flag2820, label %add.ov.fail2821, label %add.ov.ok2822

add.ov.fail2821:                                  ; preds = %add.ov.ok2816
  %265 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2822:                                    ; preds = %add.ov.ok2816
  %loadtmp2823 = load i32, ptr %boss_y, align 4
  %add.ov.res2824 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2823, i32 37)
  %add.val2825 = extractvalue { i32, i1 } %add.ov.res2824, 0
  %add.ov.flag2826 = extractvalue { i32, i1 } %add.ov.res2824, 1
  br i1 %add.ov.flag2826, label %add.ov.fail2827, label %add.ov.ok2828

add.ov.fail2827:                                  ; preds = %add.ov.ok2822
  %266 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2828:                                    ; preds = %add.ov.ok2822
  %loadtmp2829 = load i32, ptr %sy, align 4
  %add.ov.res2830 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2825, i32 %loadtmp2829)
  %add.val2831 = extractvalue { i32, i1 } %add.ov.res2830, 0
  %add.ov.flag2832 = extractvalue { i32, i1 } %add.ov.res2830, 1
  br i1 %add.ov.flag2832, label %add.ov.fail2833, label %add.ov.ok2834

add.ov.fail2833:                                  ; preds = %add.ov.ok2828
  %267 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2834:                                    ; preds = %add.ov.ok2828
  %loadtmp2835 = load i32, ptr %c_red, align 4
  call void @DrawCircle(i32 %add.val2819, i32 %add.val2831, float 1.800000e+01, i32 %loadtmp2835)
  %loadtmp2836 = load i32, ptr %boss_x, align 4
  %add.ov.res2837 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2836, i32 50)
  %add.val2838 = extractvalue { i32, i1 } %add.ov.res2837, 0
  %add.ov.flag2839 = extractvalue { i32, i1 } %add.ov.res2837, 1
  br i1 %add.ov.flag2839, label %add.ov.fail2840, label %add.ov.ok2841

add.ov.fail2840:                                  ; preds = %add.ov.ok2834
  %268 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2841:                                    ; preds = %add.ov.ok2834
  %loadtmp2842 = load i32, ptr %sx, align 4
  %add.ov.res2843 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2838, i32 %loadtmp2842)
  %add.val2844 = extractvalue { i32, i1 } %add.ov.res2843, 0
  %add.ov.flag2845 = extractvalue { i32, i1 } %add.ov.res2843, 1
  br i1 %add.ov.flag2845, label %add.ov.fail2846, label %add.ov.ok2847

add.ov.fail2846:                                  ; preds = %add.ov.ok2841
  %269 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2847:                                    ; preds = %add.ov.ok2841
  %loadtmp2848 = load i32, ptr %boss_y, align 4
  %add.ov.res2849 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2848, i32 37)
  %add.val2850 = extractvalue { i32, i1 } %add.ov.res2849, 0
  %add.ov.flag2851 = extractvalue { i32, i1 } %add.ov.res2849, 1
  br i1 %add.ov.flag2851, label %add.ov.fail2852, label %add.ov.ok2853

add.ov.fail2852:                                  ; preds = %add.ov.ok2847
  %270 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2853:                                    ; preds = %add.ov.ok2847
  %loadtmp2854 = load i32, ptr %sy, align 4
  %add.ov.res2855 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val2850, i32 %loadtmp2854)
  %add.val2856 = extractvalue { i32, i1 } %add.ov.res2855, 0
  %add.ov.flag2857 = extractvalue { i32, i1 } %add.ov.res2855, 1
  br i1 %add.ov.flag2857, label %add.ov.fail2858, label %add.ov.ok2859

add.ov.fail2858:                                  ; preds = %add.ov.ok2853
  %271 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2859:                                    ; preds = %add.ov.ok2853
  %loadtmp2860 = load i32, ptr %c_gold, align 4
  call void @DrawCircleLines(i32 %add.val2844, i32 %add.val2856, float 2.600000e+01, i32 %loadtmp2860)
  %loadtmp2861 = load i32, ptr %H, align 4
  %sub.ov.res2862 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2861, i32 30)
  %sub.val2863 = extractvalue { i32, i1 } %sub.ov.res2862, 0
  %sub.ov.flag2864 = extractvalue { i32, i1 } %sub.ov.res2862, 1
  br i1 %sub.ov.flag2864, label %sub.ov.fail2865, label %sub.ov.ok2866

sub.ov.fail2865:                                  ; preds = %add.ov.ok2859
  %272 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2866:                                    ; preds = %add.ov.ok2859
  %loadtmp2867 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 212, i32 %sub.val2863, i32 600, i32 16, i32 %loadtmp2867)
  %loadtmp2868 = load i32, ptr %H, align 4
  %sub.ov.res2869 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2868, i32 30)
  %sub.val2870 = extractvalue { i32, i1 } %sub.ov.res2869, 0
  %sub.ov.flag2871 = extractvalue { i32, i1 } %sub.ov.res2869, 1
  br i1 %sub.ov.flag2871, label %sub.ov.fail2872, label %sub.ov.ok2873

sub.ov.fail2872:                                  ; preds = %sub.ov.ok2866
  %273 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2873:                                    ; preds = %sub.ov.ok2866
  %loadtmp2874 = load i32, ptr %boss_hp, align 4
  %mul.ov.res2875 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp2874, i32 600)
  %mul.val2876 = extractvalue { i32, i1 } %mul.ov.res2875, 0
  %mul.ov.flag2877 = extractvalue { i32, i1 } %mul.ov.res2875, 1
  br i1 %mul.ov.flag2877, label %mul.ov.fail2878, label %mul.ov.ok2879

mul.ov.fail2878:                                  ; preds = %sub.ov.ok2873
  %274 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok2879:                                    ; preds = %sub.ov.ok2873
  %loadtmp2880 = load i32, ptr %boss_max, align 4
  %div.iszero2881 = icmp eq i32 %loadtmp2880, 0
  %div.ismin2882 = icmp eq i32 %mul.val2876, -2147483648
  %div.isneg12883 = icmp eq i32 %loadtmp2880, -1
  %div.ov2884 = and i1 %div.ismin2882, %div.isneg12883
  %div.bad2885 = or i1 %div.iszero2881, %div.ov2884
  br i1 %div.bad2885, label %div.fail2886, label %div.ok2887

div.fail2886:                                     ; preds = %mul.ov.ok2879
  %275 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok2887:                                       ; preds = %mul.ov.ok2879
  %sdiv2888 = sdiv i32 %mul.val2876, %loadtmp2880
  %loadtmp2889 = load i32, ptr %c_pur, align 4
  call void @DrawRectangle(i32 212, i32 %sub.val2870, i32 %sdiv2888, i32 16, i32 %loadtmp2889)
  %loadtmp2890 = load i32, ptr %H, align 4
  %sub.ov.res2891 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2890, i32 30)
  %sub.val2892 = extractvalue { i32, i1 } %sub.ov.res2891, 0
  %sub.ov.flag2893 = extractvalue { i32, i1 } %sub.ov.res2891, 1
  br i1 %sub.ov.flag2893, label %sub.ov.fail2894, label %sub.ov.ok2895

sub.ov.fail2894:                                  ; preds = %div.ok2887
  %276 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2895:                                    ; preds = %div.ok2887
  %loadtmp2896 = load i32, ptr %c_white, align 4
  call void @DrawRectangleLines(i32 212, i32 %sub.val2892, i32 600, i32 16, i32 %loadtmp2896)
  %loadtmp2897 = load i32, ptr %W, align 4
  %div.ismin2898 = icmp eq i32 %loadtmp2897, -2147483648
  %div.ov2899 = and i1 %div.ismin2898, false
  %div.bad2900 = or i1 false, %div.ov2899
  br i1 %div.bad2900, label %div.fail2901, label %div.ok2902

div.fail2901:                                     ; preds = %sub.ov.ok2895
  %277 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok2902:                                       ; preds = %sub.ov.ok2895
  %sdiv2903 = sdiv i32 %loadtmp2897, 2
  %sub.ov.res2904 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %sdiv2903, i32 48)
  %sub.val2905 = extractvalue { i32, i1 } %sub.ov.res2904, 0
  %sub.ov.flag2906 = extractvalue { i32, i1 } %sub.ov.res2904, 1
  br i1 %sub.ov.flag2906, label %sub.ov.fail2907, label %sub.ov.ok2908

sub.ov.fail2907:                                  ; preds = %div.ok2902
  %278 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2908:                                    ; preds = %div.ok2902
  %loadtmp2909 = load i32, ptr %H, align 4
  %sub.ov.res2910 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp2909, i32 52)
  %sub.val2911 = extractvalue { i32, i1 } %sub.ov.res2910, 0
  %sub.ov.flag2912 = extractvalue { i32, i1 } %sub.ov.res2910, 1
  br i1 %sub.ov.flag2912, label %sub.ov.fail2913, label %sub.ov.ok2914

sub.ov.fail2913:                                  ; preds = %sub.ov.ok2908
  %279 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok2914:                                    ; preds = %sub.ov.ok2908
  %loadtmp2915 = load i32, ptr %c_pur, align 4
  call void @DrawText(ptr @gstr.11, i32 %sub.val2905, i32 %sub.val2911, i32 16, i32 %loadtmp2915)
  br label %if.end2770

while.cond2916:                                   ; preds = %add.ov.ok3304, %if.end2770
  %loadtmp2919 = load i32, ptr %de, align 4
  %loadtmp2920 = load i32, ptr %MAX_E, align 4
  %slt2921 = icmp slt i32 %loadtmp2919, %loadtmp2920
  br i1 %slt2921, label %while.body2917, label %while.exit2918

while.body2917:                                   ; preds = %while.cond2916
  %loadtmp2922 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp2923 = load i32, ptr %de, align 4
  %sext2924 = sext i32 %loadtmp2923 to i64
  store { ptr, i64, i64 } %loadtmp2922, ptr %list.tmp2925, align 8
  %list.idx.len.ptr2926 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2925, i32 0, i32 1
  %list.idx.len2927 = load i64, ptr %list.idx.len.ptr2926, align 8
  %list.idx.neg2928 = icmp slt i64 %sext2924, 0
  %list.idx.oob2929 = icmp sge i64 %sext2924, %list.idx.len2927
  %list.idx.bad2930 = or i1 %list.idx.neg2928, %list.idx.oob2929
  br i1 %list.idx.bad2930, label %list.idx.fail2931, label %list.idx.ok2932

while.exit2918:                                   ; preds = %while.cond2916
  %loadtmp3305 = load i32, ptr %px, align 4
  %add.ov.res3306 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3305, i32 16)
  %add.val3307 = extractvalue { i32, i1 } %add.ov.res3306, 0
  %add.ov.flag3308 = extractvalue { i32, i1 } %add.ov.res3306, 1
  br i1 %add.ov.flag3308, label %add.ov.fail3309, label %add.ov.ok3310

list.idx.fail2931:                                ; preds = %while.body2917
  %280 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2932:                                  ; preds = %while.body2917
  %list.data.ptr2933 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2925, i32 0, i32 0
  %list.data2934 = load ptr, ptr %list.data.ptr2933, align 8
  %list.elem.ptr2935 = getelementptr i32, ptr %list.data2934, i64 %sext2924
  %loadtmp2936 = load i32, ptr %list.elem.ptr2935, align 4
  %sgt2937 = icmp sgt i32 %loadtmp2936, 0
  br i1 %sgt2937, label %if.then2938, label %if.end2939

if.then2938:                                      ; preds = %list.idx.ok2932
  %loadtmp2940 = load { ptr, i64, i64 }, ptr %etype, align 8
  %loadtmp2941 = load i32, ptr %de, align 4
  %sext2942 = sext i32 %loadtmp2941 to i64
  store { ptr, i64, i64 } %loadtmp2940, ptr %list.tmp2943, align 8
  %list.idx.len.ptr2944 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2943, i32 0, i32 1
  %list.idx.len2945 = load i64, ptr %list.idx.len.ptr2944, align 8
  %list.idx.neg2946 = icmp slt i64 %sext2942, 0
  %list.idx.oob2947 = icmp sge i64 %sext2942, %list.idx.len2945
  %list.idx.bad2948 = or i1 %list.idx.neg2946, %list.idx.oob2947
  br i1 %list.idx.bad2948, label %list.idx.fail2949, label %list.idx.ok2950

if.end2939:                                       ; preds = %div.ok3296, %list.idx.ok2932
  %loadtmp3299 = load i32, ptr %de, align 4
  %add.ov.res3300 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3299, i32 1)
  %add.val3301 = extractvalue { i32, i1 } %add.ov.res3300, 0
  %add.ov.flag3302 = extractvalue { i32, i1 } %add.ov.res3300, 1
  br i1 %add.ov.flag3302, label %add.ov.fail3303, label %add.ov.ok3304

list.idx.fail2949:                                ; preds = %if.then2938
  %281 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2950:                                  ; preds = %if.then2938
  %list.data.ptr2951 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2943, i32 0, i32 0
  %list.data2952 = load ptr, ptr %list.data.ptr2951, align 8
  %list.elem.ptr2953 = getelementptr i32, ptr %list.data2952, i64 %sext2942
  %loadtmp2954 = load i32, ptr %list.elem.ptr2953, align 4
  %eq2955 = icmp eq i32 %loadtmp2954, 1
  br i1 %eq2955, label %if.then2956, label %if.else2957

if.then2956:                                      ; preds = %list.idx.ok2950
  %loadtmp2959 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp2960 = load i32, ptr %de, align 4
  %sext2961 = sext i32 %loadtmp2960 to i64
  store { ptr, i64, i64 } %loadtmp2959, ptr %list.tmp2962, align 8
  %list.idx.len.ptr2963 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2962, i32 0, i32 1
  %list.idx.len2964 = load i64, ptr %list.idx.len.ptr2963, align 8
  %list.idx.neg2965 = icmp slt i64 %sext2961, 0
  %list.idx.oob2966 = icmp sge i64 %sext2961, %list.idx.len2964
  %list.idx.bad2967 = or i1 %list.idx.neg2965, %list.idx.oob2966
  br i1 %list.idx.bad2967, label %list.idx.fail2968, label %list.idx.ok2969

if.else2957:                                      ; preds = %list.idx.ok2950
  %loadtmp3002 = load { ptr, i64, i64 }, ptr %etype, align 8
  %loadtmp3003 = load i32, ptr %de, align 4
  %sext3004 = sext i32 %loadtmp3003 to i64
  store { ptr, i64, i64 } %loadtmp3002, ptr %list.tmp3005, align 8
  %list.idx.len.ptr3006 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3005, i32 0, i32 1
  %list.idx.len3007 = load i64, ptr %list.idx.len.ptr3006, align 8
  %list.idx.neg3008 = icmp slt i64 %sext3004, 0
  %list.idx.oob3009 = icmp sge i64 %sext3004, %list.idx.len3007
  %list.idx.bad3010 = or i1 %list.idx.neg3008, %list.idx.oob3009
  br i1 %list.idx.bad3010, label %list.idx.fail3011, label %list.idx.ok3012

if.end2958:                                       ; preds = %if.end3020, %add.ov.ok3000
  %loadtmp3107 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp3108 = load i32, ptr %de, align 4
  %sext3109 = sext i32 %loadtmp3108 to i64
  store { ptr, i64, i64 } %loadtmp3107, ptr %list.tmp3110, align 8
  %list.idx.len.ptr3111 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3110, i32 0, i32 1
  %list.idx.len3112 = load i64, ptr %list.idx.len.ptr3111, align 8
  %list.idx.neg3113 = icmp slt i64 %sext3109, 0
  %list.idx.oob3114 = icmp sge i64 %sext3109, %list.idx.len3112
  %list.idx.bad3115 = or i1 %list.idx.neg3113, %list.idx.oob3114
  br i1 %list.idx.bad3115, label %list.idx.fail3116, label %list.idx.ok3117

list.idx.fail2968:                                ; preds = %if.then2956
  %282 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2969:                                  ; preds = %if.then2956
  %list.data.ptr2970 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2962, i32 0, i32 0
  %list.data2971 = load ptr, ptr %list.data.ptr2970, align 8
  %list.elem.ptr2972 = getelementptr i32, ptr %list.data2971, i64 %sext2961
  %loadtmp2973 = load i32, ptr %list.elem.ptr2972, align 4
  %loadtmp2974 = load i32, ptr %sx, align 4
  %add.ov.res2975 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2973, i32 %loadtmp2974)
  %add.val2976 = extractvalue { i32, i1 } %add.ov.res2975, 0
  %add.ov.flag2977 = extractvalue { i32, i1 } %add.ov.res2975, 1
  br i1 %add.ov.flag2977, label %add.ov.fail2978, label %add.ov.ok2979

add.ov.fail2978:                                  ; preds = %list.idx.ok2969
  %283 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok2979:                                    ; preds = %list.idx.ok2969
  %loadtmp2980 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp2981 = load i32, ptr %de, align 4
  %sext2982 = sext i32 %loadtmp2981 to i64
  store { ptr, i64, i64 } %loadtmp2980, ptr %list.tmp2983, align 8
  %list.idx.len.ptr2984 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2983, i32 0, i32 1
  %list.idx.len2985 = load i64, ptr %list.idx.len.ptr2984, align 8
  %list.idx.neg2986 = icmp slt i64 %sext2982, 0
  %list.idx.oob2987 = icmp sge i64 %sext2982, %list.idx.len2985
  %list.idx.bad2988 = or i1 %list.idx.neg2986, %list.idx.oob2987
  br i1 %list.idx.bad2988, label %list.idx.fail2989, label %list.idx.ok2990

list.idx.fail2989:                                ; preds = %add.ov.ok2979
  %284 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok2990:                                  ; preds = %add.ov.ok2979
  %list.data.ptr2991 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp2983, i32 0, i32 0
  %list.data2992 = load ptr, ptr %list.data.ptr2991, align 8
  %list.elem.ptr2993 = getelementptr i32, ptr %list.data2992, i64 %sext2982
  %loadtmp2994 = load i32, ptr %list.elem.ptr2993, align 4
  %loadtmp2995 = load i32, ptr %sy, align 4
  %add.ov.res2996 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp2994, i32 %loadtmp2995)
  %add.val2997 = extractvalue { i32, i1 } %add.ov.res2996, 0
  %add.ov.flag2998 = extractvalue { i32, i1 } %add.ov.res2996, 1
  br i1 %add.ov.flag2998, label %add.ov.fail2999, label %add.ov.ok3000

add.ov.fail2999:                                  ; preds = %list.idx.ok2990
  %285 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3000:                                    ; preds = %list.idx.ok2990
  %loadtmp3001 = load i32, ptr %c_org, align 4
  call void @DrawRectangle(i32 %add.val2976, i32 %add.val2997, i32 32, i32 32, i32 %loadtmp3001)
  br label %if.end2958

list.idx.fail3011:                                ; preds = %if.else2957
  %286 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3012:                                  ; preds = %if.else2957
  %list.data.ptr3013 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3005, i32 0, i32 0
  %list.data3014 = load ptr, ptr %list.data.ptr3013, align 8
  %list.elem.ptr3015 = getelementptr i32, ptr %list.data3014, i64 %sext3004
  %loadtmp3016 = load i32, ptr %list.elem.ptr3015, align 4
  %eq3017 = icmp eq i32 %loadtmp3016, 2
  br i1 %eq3017, label %if.then3018, label %if.else3019

if.then3018:                                      ; preds = %list.idx.ok3012
  %loadtmp3021 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp3022 = load i32, ptr %de, align 4
  %sext3023 = sext i32 %loadtmp3022 to i64
  store { ptr, i64, i64 } %loadtmp3021, ptr %list.tmp3024, align 8
  %list.idx.len.ptr3025 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3024, i32 0, i32 1
  %list.idx.len3026 = load i64, ptr %list.idx.len.ptr3025, align 8
  %list.idx.neg3027 = icmp slt i64 %sext3023, 0
  %list.idx.oob3028 = icmp sge i64 %sext3023, %list.idx.len3026
  %list.idx.bad3029 = or i1 %list.idx.neg3027, %list.idx.oob3028
  br i1 %list.idx.bad3029, label %list.idx.fail3030, label %list.idx.ok3031

if.else3019:                                      ; preds = %list.idx.ok3012
  %loadtmp3064 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp3065 = load i32, ptr %de, align 4
  %sext3066 = sext i32 %loadtmp3065 to i64
  store { ptr, i64, i64 } %loadtmp3064, ptr %list.tmp3067, align 8
  %list.idx.len.ptr3068 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3067, i32 0, i32 1
  %list.idx.len3069 = load i64, ptr %list.idx.len.ptr3068, align 8
  %list.idx.neg3070 = icmp slt i64 %sext3066, 0
  %list.idx.oob3071 = icmp sge i64 %sext3066, %list.idx.len3069
  %list.idx.bad3072 = or i1 %list.idx.neg3070, %list.idx.oob3071
  br i1 %list.idx.bad3072, label %list.idx.fail3073, label %list.idx.ok3074

if.end3020:                                       ; preds = %add.ov.ok3105, %add.ov.ok3062
  br label %if.end2958

list.idx.fail3030:                                ; preds = %if.then3018
  %287 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3031:                                  ; preds = %if.then3018
  %list.data.ptr3032 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3024, i32 0, i32 0
  %list.data3033 = load ptr, ptr %list.data.ptr3032, align 8
  %list.elem.ptr3034 = getelementptr i32, ptr %list.data3033, i64 %sext3023
  %loadtmp3035 = load i32, ptr %list.elem.ptr3034, align 4
  %loadtmp3036 = load i32, ptr %sx, align 4
  %add.ov.res3037 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3035, i32 %loadtmp3036)
  %add.val3038 = extractvalue { i32, i1 } %add.ov.res3037, 0
  %add.ov.flag3039 = extractvalue { i32, i1 } %add.ov.res3037, 1
  br i1 %add.ov.flag3039, label %add.ov.fail3040, label %add.ov.ok3041

add.ov.fail3040:                                  ; preds = %list.idx.ok3031
  %288 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3041:                                    ; preds = %list.idx.ok3031
  %loadtmp3042 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp3043 = load i32, ptr %de, align 4
  %sext3044 = sext i32 %loadtmp3043 to i64
  store { ptr, i64, i64 } %loadtmp3042, ptr %list.tmp3045, align 8
  %list.idx.len.ptr3046 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3045, i32 0, i32 1
  %list.idx.len3047 = load i64, ptr %list.idx.len.ptr3046, align 8
  %list.idx.neg3048 = icmp slt i64 %sext3044, 0
  %list.idx.oob3049 = icmp sge i64 %sext3044, %list.idx.len3047
  %list.idx.bad3050 = or i1 %list.idx.neg3048, %list.idx.oob3049
  br i1 %list.idx.bad3050, label %list.idx.fail3051, label %list.idx.ok3052

list.idx.fail3051:                                ; preds = %add.ov.ok3041
  %289 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3052:                                  ; preds = %add.ov.ok3041
  %list.data.ptr3053 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3045, i32 0, i32 0
  %list.data3054 = load ptr, ptr %list.data.ptr3053, align 8
  %list.elem.ptr3055 = getelementptr i32, ptr %list.data3054, i64 %sext3044
  %loadtmp3056 = load i32, ptr %list.elem.ptr3055, align 4
  %loadtmp3057 = load i32, ptr %sy, align 4
  %add.ov.res3058 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3056, i32 %loadtmp3057)
  %add.val3059 = extractvalue { i32, i1 } %add.ov.res3058, 0
  %add.ov.flag3060 = extractvalue { i32, i1 } %add.ov.res3058, 1
  br i1 %add.ov.flag3060, label %add.ov.fail3061, label %add.ov.ok3062

add.ov.fail3061:                                  ; preds = %list.idx.ok3052
  %290 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3062:                                    ; preds = %list.idx.ok3052
  %loadtmp3063 = load i32, ptr %c_pur, align 4
  call void @DrawRectangle(i32 %add.val3038, i32 %add.val3059, i32 32, i32 32, i32 %loadtmp3063)
  br label %if.end3020

list.idx.fail3073:                                ; preds = %if.else3019
  %291 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3074:                                  ; preds = %if.else3019
  %list.data.ptr3075 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3067, i32 0, i32 0
  %list.data3076 = load ptr, ptr %list.data.ptr3075, align 8
  %list.elem.ptr3077 = getelementptr i32, ptr %list.data3076, i64 %sext3066
  %loadtmp3078 = load i32, ptr %list.elem.ptr3077, align 4
  %loadtmp3079 = load i32, ptr %sx, align 4
  %add.ov.res3080 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3078, i32 %loadtmp3079)
  %add.val3081 = extractvalue { i32, i1 } %add.ov.res3080, 0
  %add.ov.flag3082 = extractvalue { i32, i1 } %add.ov.res3080, 1
  br i1 %add.ov.flag3082, label %add.ov.fail3083, label %add.ov.ok3084

add.ov.fail3083:                                  ; preds = %list.idx.ok3074
  %292 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3084:                                    ; preds = %list.idx.ok3074
  %loadtmp3085 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp3086 = load i32, ptr %de, align 4
  %sext3087 = sext i32 %loadtmp3086 to i64
  store { ptr, i64, i64 } %loadtmp3085, ptr %list.tmp3088, align 8
  %list.idx.len.ptr3089 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3088, i32 0, i32 1
  %list.idx.len3090 = load i64, ptr %list.idx.len.ptr3089, align 8
  %list.idx.neg3091 = icmp slt i64 %sext3087, 0
  %list.idx.oob3092 = icmp sge i64 %sext3087, %list.idx.len3090
  %list.idx.bad3093 = or i1 %list.idx.neg3091, %list.idx.oob3092
  br i1 %list.idx.bad3093, label %list.idx.fail3094, label %list.idx.ok3095

list.idx.fail3094:                                ; preds = %add.ov.ok3084
  %293 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3095:                                  ; preds = %add.ov.ok3084
  %list.data.ptr3096 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3088, i32 0, i32 0
  %list.data3097 = load ptr, ptr %list.data.ptr3096, align 8
  %list.elem.ptr3098 = getelementptr i32, ptr %list.data3097, i64 %sext3087
  %loadtmp3099 = load i32, ptr %list.elem.ptr3098, align 4
  %loadtmp3100 = load i32, ptr %sy, align 4
  %add.ov.res3101 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3099, i32 %loadtmp3100)
  %add.val3102 = extractvalue { i32, i1 } %add.ov.res3101, 0
  %add.ov.flag3103 = extractvalue { i32, i1 } %add.ov.res3101, 1
  br i1 %add.ov.flag3103, label %add.ov.fail3104, label %add.ov.ok3105

add.ov.fail3104:                                  ; preds = %list.idx.ok3095
  %294 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3105:                                    ; preds = %list.idx.ok3095
  %loadtmp3106 = load i32, ptr %c_red, align 4
  call void @DrawRectangle(i32 %add.val3081, i32 %add.val3102, i32 32, i32 32, i32 %loadtmp3106)
  br label %if.end3020

list.idx.fail3116:                                ; preds = %if.end2958
  %295 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3117:                                  ; preds = %if.end2958
  %list.data.ptr3118 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3110, i32 0, i32 0
  %list.data3119 = load ptr, ptr %list.data.ptr3118, align 8
  %list.elem.ptr3120 = getelementptr i32, ptr %list.data3119, i64 %sext3109
  %loadtmp3121 = load i32, ptr %list.elem.ptr3120, align 4
  %add.ov.res3122 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3121, i32 16)
  %add.val3123 = extractvalue { i32, i1 } %add.ov.res3122, 0
  %add.ov.flag3124 = extractvalue { i32, i1 } %add.ov.res3122, 1
  br i1 %add.ov.flag3124, label %add.ov.fail3125, label %add.ov.ok3126

add.ov.fail3125:                                  ; preds = %list.idx.ok3117
  %296 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3126:                                    ; preds = %list.idx.ok3117
  %loadtmp3127 = load i32, ptr %sx, align 4
  %add.ov.res3128 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3123, i32 %loadtmp3127)
  %add.val3129 = extractvalue { i32, i1 } %add.ov.res3128, 0
  %add.ov.flag3130 = extractvalue { i32, i1 } %add.ov.res3128, 1
  br i1 %add.ov.flag3130, label %add.ov.fail3131, label %add.ov.ok3132

add.ov.fail3131:                                  ; preds = %add.ov.ok3126
  %297 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3132:                                    ; preds = %add.ov.ok3126
  %loadtmp3133 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp3134 = load i32, ptr %de, align 4
  %sext3135 = sext i32 %loadtmp3134 to i64
  store { ptr, i64, i64 } %loadtmp3133, ptr %list.tmp3136, align 8
  %list.idx.len.ptr3137 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3136, i32 0, i32 1
  %list.idx.len3138 = load i64, ptr %list.idx.len.ptr3137, align 8
  %list.idx.neg3139 = icmp slt i64 %sext3135, 0
  %list.idx.oob3140 = icmp sge i64 %sext3135, %list.idx.len3138
  %list.idx.bad3141 = or i1 %list.idx.neg3139, %list.idx.oob3140
  br i1 %list.idx.bad3141, label %list.idx.fail3142, label %list.idx.ok3143

list.idx.fail3142:                                ; preds = %add.ov.ok3132
  %298 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3143:                                  ; preds = %add.ov.ok3132
  %list.data.ptr3144 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3136, i32 0, i32 0
  %list.data3145 = load ptr, ptr %list.data.ptr3144, align 8
  %list.elem.ptr3146 = getelementptr i32, ptr %list.data3145, i64 %sext3135
  %loadtmp3147 = load i32, ptr %list.elem.ptr3146, align 4
  %add.ov.res3148 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3147, i32 16)
  %add.val3149 = extractvalue { i32, i1 } %add.ov.res3148, 0
  %add.ov.flag3150 = extractvalue { i32, i1 } %add.ov.res3148, 1
  br i1 %add.ov.flag3150, label %add.ov.fail3151, label %add.ov.ok3152

add.ov.fail3151:                                  ; preds = %list.idx.ok3143
  %299 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3152:                                    ; preds = %list.idx.ok3143
  %loadtmp3153 = load i32, ptr %sy, align 4
  %add.ov.res3154 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3149, i32 %loadtmp3153)
  %add.val3155 = extractvalue { i32, i1 } %add.ov.res3154, 0
  %add.ov.flag3156 = extractvalue { i32, i1 } %add.ov.res3154, 1
  br i1 %add.ov.flag3156, label %add.ov.fail3157, label %add.ov.ok3158

add.ov.fail3157:                                  ; preds = %add.ov.ok3152
  %300 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3158:                                    ; preds = %add.ov.ok3152
  %loadtmp3159 = load i32, ptr %c_hud, align 4
  call void @DrawCircle(i32 %add.val3129, i32 %add.val3155, float 8.000000e+00, i32 %loadtmp3159)
  %loadtmp3160 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp3161 = load i32, ptr %de, align 4
  %sext3162 = sext i32 %loadtmp3161 to i64
  store { ptr, i64, i64 } %loadtmp3160, ptr %list.tmp3163, align 8
  %list.idx.len.ptr3164 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3163, i32 0, i32 1
  %list.idx.len3165 = load i64, ptr %list.idx.len.ptr3164, align 8
  %list.idx.neg3166 = icmp slt i64 %sext3162, 0
  %list.idx.oob3167 = icmp sge i64 %sext3162, %list.idx.len3165
  %list.idx.bad3168 = or i1 %list.idx.neg3166, %list.idx.oob3167
  br i1 %list.idx.bad3168, label %list.idx.fail3169, label %list.idx.ok3170

list.idx.fail3169:                                ; preds = %add.ov.ok3158
  %301 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3170:                                  ; preds = %add.ov.ok3158
  %list.data.ptr3171 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3163, i32 0, i32 0
  %list.data3172 = load ptr, ptr %list.data.ptr3171, align 8
  %list.elem.ptr3173 = getelementptr i32, ptr %list.data3172, i64 %sext3162
  %loadtmp3174 = load i32, ptr %list.elem.ptr3173, align 4
  %loadtmp3175 = load i32, ptr %sx, align 4
  %add.ov.res3176 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3174, i32 %loadtmp3175)
  %add.val3177 = extractvalue { i32, i1 } %add.ov.res3176, 0
  %add.ov.flag3178 = extractvalue { i32, i1 } %add.ov.res3176, 1
  br i1 %add.ov.flag3178, label %add.ov.fail3179, label %add.ov.ok3180

add.ov.fail3179:                                  ; preds = %list.idx.ok3170
  %302 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3180:                                    ; preds = %list.idx.ok3170
  %loadtmp3181 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp3182 = load i32, ptr %de, align 4
  %sext3183 = sext i32 %loadtmp3182 to i64
  store { ptr, i64, i64 } %loadtmp3181, ptr %list.tmp3184, align 8
  %list.idx.len.ptr3185 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3184, i32 0, i32 1
  %list.idx.len3186 = load i64, ptr %list.idx.len.ptr3185, align 8
  %list.idx.neg3187 = icmp slt i64 %sext3183, 0
  %list.idx.oob3188 = icmp sge i64 %sext3183, %list.idx.len3186
  %list.idx.bad3189 = or i1 %list.idx.neg3187, %list.idx.oob3188
  br i1 %list.idx.bad3189, label %list.idx.fail3190, label %list.idx.ok3191

list.idx.fail3190:                                ; preds = %add.ov.ok3180
  %303 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3191:                                  ; preds = %add.ov.ok3180
  %list.data.ptr3192 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3184, i32 0, i32 0
  %list.data3193 = load ptr, ptr %list.data.ptr3192, align 8
  %list.elem.ptr3194 = getelementptr i32, ptr %list.data3193, i64 %sext3183
  %loadtmp3195 = load i32, ptr %list.elem.ptr3194, align 4
  %sub.ov.res3196 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp3195, i32 8)
  %sub.val3197 = extractvalue { i32, i1 } %sub.ov.res3196, 0
  %sub.ov.flag3198 = extractvalue { i32, i1 } %sub.ov.res3196, 1
  br i1 %sub.ov.flag3198, label %sub.ov.fail3199, label %sub.ov.ok3200

sub.ov.fail3199:                                  ; preds = %list.idx.ok3191
  %304 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok3200:                                    ; preds = %list.idx.ok3191
  %loadtmp3201 = load i32, ptr %sy, align 4
  %add.ov.res3202 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %sub.val3197, i32 %loadtmp3201)
  %add.val3203 = extractvalue { i32, i1 } %add.ov.res3202, 0
  %add.ov.flag3204 = extractvalue { i32, i1 } %add.ov.res3202, 1
  br i1 %add.ov.flag3204, label %add.ov.fail3205, label %add.ov.ok3206

add.ov.fail3205:                                  ; preds = %sub.ov.ok3200
  %305 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3206:                                    ; preds = %sub.ov.ok3200
  %loadtmp3207 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 %add.val3177, i32 %add.val3203, i32 32, i32 5, i32 %loadtmp3207)
  %loadtmp3208 = load { ptr, i64, i64 }, ptr %ex, align 8
  %loadtmp3209 = load i32, ptr %de, align 4
  %sext3210 = sext i32 %loadtmp3209 to i64
  store { ptr, i64, i64 } %loadtmp3208, ptr %list.tmp3211, align 8
  %list.idx.len.ptr3212 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3211, i32 0, i32 1
  %list.idx.len3213 = load i64, ptr %list.idx.len.ptr3212, align 8
  %list.idx.neg3214 = icmp slt i64 %sext3210, 0
  %list.idx.oob3215 = icmp sge i64 %sext3210, %list.idx.len3213
  %list.idx.bad3216 = or i1 %list.idx.neg3214, %list.idx.oob3215
  br i1 %list.idx.bad3216, label %list.idx.fail3217, label %list.idx.ok3218

list.idx.fail3217:                                ; preds = %add.ov.ok3206
  %306 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3218:                                  ; preds = %add.ov.ok3206
  %list.data.ptr3219 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3211, i32 0, i32 0
  %list.data3220 = load ptr, ptr %list.data.ptr3219, align 8
  %list.elem.ptr3221 = getelementptr i32, ptr %list.data3220, i64 %sext3210
  %loadtmp3222 = load i32, ptr %list.elem.ptr3221, align 4
  %loadtmp3223 = load i32, ptr %sx, align 4
  %add.ov.res3224 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3222, i32 %loadtmp3223)
  %add.val3225 = extractvalue { i32, i1 } %add.ov.res3224, 0
  %add.ov.flag3226 = extractvalue { i32, i1 } %add.ov.res3224, 1
  br i1 %add.ov.flag3226, label %add.ov.fail3227, label %add.ov.ok3228

add.ov.fail3227:                                  ; preds = %list.idx.ok3218
  %307 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3228:                                    ; preds = %list.idx.ok3218
  %loadtmp3229 = load { ptr, i64, i64 }, ptr %ey, align 8
  %loadtmp3230 = load i32, ptr %de, align 4
  %sext3231 = sext i32 %loadtmp3230 to i64
  store { ptr, i64, i64 } %loadtmp3229, ptr %list.tmp3232, align 8
  %list.idx.len.ptr3233 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3232, i32 0, i32 1
  %list.idx.len3234 = load i64, ptr %list.idx.len.ptr3233, align 8
  %list.idx.neg3235 = icmp slt i64 %sext3231, 0
  %list.idx.oob3236 = icmp sge i64 %sext3231, %list.idx.len3234
  %list.idx.bad3237 = or i1 %list.idx.neg3235, %list.idx.oob3236
  br i1 %list.idx.bad3237, label %list.idx.fail3238, label %list.idx.ok3239

list.idx.fail3238:                                ; preds = %add.ov.ok3228
  %308 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3239:                                  ; preds = %add.ov.ok3228
  %list.data.ptr3240 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3232, i32 0, i32 0
  %list.data3241 = load ptr, ptr %list.data.ptr3240, align 8
  %list.elem.ptr3242 = getelementptr i32, ptr %list.data3241, i64 %sext3231
  %loadtmp3243 = load i32, ptr %list.elem.ptr3242, align 4
  %sub.ov.res3244 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp3243, i32 8)
  %sub.val3245 = extractvalue { i32, i1 } %sub.ov.res3244, 0
  %sub.ov.flag3246 = extractvalue { i32, i1 } %sub.ov.res3244, 1
  br i1 %sub.ov.flag3246, label %sub.ov.fail3247, label %sub.ov.ok3248

sub.ov.fail3247:                                  ; preds = %list.idx.ok3239
  %309 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok3248:                                    ; preds = %list.idx.ok3239
  %loadtmp3249 = load i32, ptr %sy, align 4
  %add.ov.res3250 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %sub.val3245, i32 %loadtmp3249)
  %add.val3251 = extractvalue { i32, i1 } %add.ov.res3250, 0
  %add.ov.flag3252 = extractvalue { i32, i1 } %add.ov.res3250, 1
  br i1 %add.ov.flag3252, label %add.ov.fail3253, label %add.ov.ok3254

add.ov.fail3253:                                  ; preds = %sub.ov.ok3248
  %310 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3254:                                    ; preds = %sub.ov.ok3248
  %loadtmp3255 = load { ptr, i64, i64 }, ptr %ehp, align 8
  %loadtmp3256 = load i32, ptr %de, align 4
  %sext3257 = sext i32 %loadtmp3256 to i64
  store { ptr, i64, i64 } %loadtmp3255, ptr %list.tmp3258, align 8
  %list.idx.len.ptr3259 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3258, i32 0, i32 1
  %list.idx.len3260 = load i64, ptr %list.idx.len.ptr3259, align 8
  %list.idx.neg3261 = icmp slt i64 %sext3257, 0
  %list.idx.oob3262 = icmp sge i64 %sext3257, %list.idx.len3260
  %list.idx.bad3263 = or i1 %list.idx.neg3261, %list.idx.oob3262
  br i1 %list.idx.bad3263, label %list.idx.fail3264, label %list.idx.ok3265

list.idx.fail3264:                                ; preds = %add.ov.ok3254
  %311 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3265:                                  ; preds = %add.ov.ok3254
  %list.data.ptr3266 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3258, i32 0, i32 0
  %list.data3267 = load ptr, ptr %list.data.ptr3266, align 8
  %list.elem.ptr3268 = getelementptr i32, ptr %list.data3267, i64 %sext3257
  %loadtmp3269 = load i32, ptr %list.elem.ptr3268, align 4
  %mul.ov.res3270 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp3269, i32 32)
  %mul.val3271 = extractvalue { i32, i1 } %mul.ov.res3270, 0
  %mul.ov.flag3272 = extractvalue { i32, i1 } %mul.ov.res3270, 1
  br i1 %mul.ov.flag3272, label %mul.ov.fail3273, label %mul.ov.ok3274

mul.ov.fail3273:                                  ; preds = %list.idx.ok3265
  %312 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok3274:                                    ; preds = %list.idx.ok3265
  %loadtmp3275 = load { ptr, i64, i64 }, ptr %emaxhp, align 8
  %loadtmp3276 = load i32, ptr %de, align 4
  %sext3277 = sext i32 %loadtmp3276 to i64
  store { ptr, i64, i64 } %loadtmp3275, ptr %list.tmp3278, align 8
  %list.idx.len.ptr3279 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3278, i32 0, i32 1
  %list.idx.len3280 = load i64, ptr %list.idx.len.ptr3279, align 8
  %list.idx.neg3281 = icmp slt i64 %sext3277, 0
  %list.idx.oob3282 = icmp sge i64 %sext3277, %list.idx.len3280
  %list.idx.bad3283 = or i1 %list.idx.neg3281, %list.idx.oob3282
  br i1 %list.idx.bad3283, label %list.idx.fail3284, label %list.idx.ok3285

list.idx.fail3284:                                ; preds = %mul.ov.ok3274
  %313 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3285:                                  ; preds = %mul.ov.ok3274
  %list.data.ptr3286 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3278, i32 0, i32 0
  %list.data3287 = load ptr, ptr %list.data.ptr3286, align 8
  %list.elem.ptr3288 = getelementptr i32, ptr %list.data3287, i64 %sext3277
  %loadtmp3289 = load i32, ptr %list.elem.ptr3288, align 4
  %div.iszero3290 = icmp eq i32 %loadtmp3289, 0
  %div.ismin3291 = icmp eq i32 %mul.val3271, -2147483648
  %div.isneg13292 = icmp eq i32 %loadtmp3289, -1
  %div.ov3293 = and i1 %div.ismin3291, %div.isneg13292
  %div.bad3294 = or i1 %div.iszero3290, %div.ov3293
  br i1 %div.bad3294, label %div.fail3295, label %div.ok3296

div.fail3295:                                     ; preds = %list.idx.ok3285
  %314 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok3296:                                       ; preds = %list.idx.ok3285
  %sdiv3297 = sdiv i32 %mul.val3271, %loadtmp3289
  %loadtmp3298 = load i32, ptr %c_grn, align 4
  call void @DrawRectangle(i32 %add.val3225, i32 %add.val3251, i32 %sdiv3297, i32 5, i32 %loadtmp3298)
  br label %if.end2939

add.ov.fail3303:                                  ; preds = %if.end2939
  %315 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3304:                                    ; preds = %if.end2939
  store i32 %add.val3301, ptr %de, align 4
  br label %while.cond2916

add.ov.fail3309:                                  ; preds = %while.exit2918
  %316 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3310:                                    ; preds = %while.exit2918
  %loadtmp3311 = load i32, ptr %sx, align 4
  %add.ov.res3312 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3307, i32 %loadtmp3311)
  %add.val3313 = extractvalue { i32, i1 } %add.ov.res3312, 0
  %add.ov.flag3314 = extractvalue { i32, i1 } %add.ov.res3312, 1
  br i1 %add.ov.flag3314, label %add.ov.fail3315, label %add.ov.ok3316

add.ov.fail3315:                                  ; preds = %add.ov.ok3310
  %317 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3316:                                    ; preds = %add.ov.ok3310
  %loadtmp3317 = load i32, ptr %py, align 4
  %add.ov.res3318 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3317, i32 16)
  %add.val3319 = extractvalue { i32, i1 } %add.ov.res3318, 0
  %add.ov.flag3320 = extractvalue { i32, i1 } %add.ov.res3318, 1
  br i1 %add.ov.flag3320, label %add.ov.fail3321, label %add.ov.ok3322

add.ov.fail3321:                                  ; preds = %add.ov.ok3316
  %318 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3322:                                    ; preds = %add.ov.ok3316
  %loadtmp3323 = load i32, ptr %sy, align 4
  %add.ov.res3324 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3319, i32 %loadtmp3323)
  %add.val3325 = extractvalue { i32, i1 } %add.ov.res3324, 0
  %add.ov.flag3326 = extractvalue { i32, i1 } %add.ov.res3324, 1
  br i1 %add.ov.flag3326, label %add.ov.fail3327, label %add.ov.ok3328

add.ov.fail3327:                                  ; preds = %add.ov.ok3322
  %319 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3328:                                    ; preds = %add.ov.ok3322
  %loadtmp3329 = load i32, ptr %c_cyan, align 4
  call void @DrawCircle(i32 %add.val3313, i32 %add.val3325, float 1.700000e+01, i32 %loadtmp3329)
  %loadtmp3330 = load i32, ptr %px, align 4
  %add.ov.res3331 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3330, i32 16)
  %add.val3332 = extractvalue { i32, i1 } %add.ov.res3331, 0
  %add.ov.flag3333 = extractvalue { i32, i1 } %add.ov.res3331, 1
  br i1 %add.ov.flag3333, label %add.ov.fail3334, label %add.ov.ok3335

add.ov.fail3334:                                  ; preds = %add.ov.ok3328
  %320 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3335:                                    ; preds = %add.ov.ok3328
  %loadtmp3336 = load i32, ptr %sx, align 4
  %add.ov.res3337 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3332, i32 %loadtmp3336)
  %add.val3338 = extractvalue { i32, i1 } %add.ov.res3337, 0
  %add.ov.flag3339 = extractvalue { i32, i1 } %add.ov.res3337, 1
  br i1 %add.ov.flag3339, label %add.ov.fail3340, label %add.ov.ok3341

add.ov.fail3340:                                  ; preds = %add.ov.ok3335
  %321 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3341:                                    ; preds = %add.ov.ok3335
  %loadtmp3342 = load i32, ptr %py, align 4
  %add.ov.res3343 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3342, i32 16)
  %add.val3344 = extractvalue { i32, i1 } %add.ov.res3343, 0
  %add.ov.flag3345 = extractvalue { i32, i1 } %add.ov.res3343, 1
  br i1 %add.ov.flag3345, label %add.ov.fail3346, label %add.ov.ok3347

add.ov.fail3346:                                  ; preds = %add.ov.ok3341
  %322 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3347:                                    ; preds = %add.ov.ok3341
  %loadtmp3348 = load i32, ptr %sy, align 4
  %add.ov.res3349 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3344, i32 %loadtmp3348)
  %add.val3350 = extractvalue { i32, i1 } %add.ov.res3349, 0
  %add.ov.flag3351 = extractvalue { i32, i1 } %add.ov.res3349, 1
  br i1 %add.ov.flag3351, label %add.ov.fail3352, label %add.ov.ok3353

add.ov.fail3352:                                  ; preds = %add.ov.ok3347
  %323 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3353:                                    ; preds = %add.ov.ok3347
  %loadtmp3354 = load i32, ptr %c_white, align 4
  call void @DrawCircle(i32 %add.val3338, i32 %add.val3350, float 9.000000e+00, i32 %loadtmp3354)
  %loadtmp3355 = load i32, ptr %px, align 4
  %add.ov.res3356 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3355, i32 16)
  %add.val3357 = extractvalue { i32, i1 } %add.ov.res3356, 0
  %add.ov.flag3358 = extractvalue { i32, i1 } %add.ov.res3356, 1
  br i1 %add.ov.flag3358, label %add.ov.fail3359, label %add.ov.ok3360

add.ov.fail3359:                                  ; preds = %add.ov.ok3353
  %324 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3360:                                    ; preds = %add.ov.ok3353
  %loadtmp3361 = load i32, ptr %sx, align 4
  %add.ov.res3362 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3357, i32 %loadtmp3361)
  %add.val3363 = extractvalue { i32, i1 } %add.ov.res3362, 0
  %add.ov.flag3364 = extractvalue { i32, i1 } %add.ov.res3362, 1
  br i1 %add.ov.flag3364, label %add.ov.fail3365, label %add.ov.ok3366

add.ov.fail3365:                                  ; preds = %add.ov.ok3360
  %325 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3366:                                    ; preds = %add.ov.ok3360
  %loadtmp3367 = load i32, ptr %py, align 4
  %add.ov.res3368 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3367, i32 16)
  %add.val3369 = extractvalue { i32, i1 } %add.ov.res3368, 0
  %add.ov.flag3370 = extractvalue { i32, i1 } %add.ov.res3368, 1
  br i1 %add.ov.flag3370, label %add.ov.fail3371, label %add.ov.ok3372

add.ov.fail3371:                                  ; preds = %add.ov.ok3366
  %326 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3372:                                    ; preds = %add.ov.ok3366
  %loadtmp3373 = load i32, ptr %sy, align 4
  %add.ov.res3374 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3369, i32 %loadtmp3373)
  %add.val3375 = extractvalue { i32, i1 } %add.ov.res3374, 0
  %add.ov.flag3376 = extractvalue { i32, i1 } %add.ov.res3374, 1
  br i1 %add.ov.flag3376, label %add.ov.fail3377, label %add.ov.ok3378

add.ov.fail3377:                                  ; preds = %add.ov.ok3372
  %327 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3378:                                    ; preds = %add.ov.ok3372
  %loadtmp3379 = load i32, ptr %px, align 4
  %add.ov.res3380 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3379, i32 16)
  %add.val3381 = extractvalue { i32, i1 } %add.ov.res3380, 0
  %add.ov.flag3382 = extractvalue { i32, i1 } %add.ov.res3380, 1
  br i1 %add.ov.flag3382, label %add.ov.fail3383, label %add.ov.ok3384

add.ov.fail3383:                                  ; preds = %add.ov.ok3378
  %328 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3384:                                    ; preds = %add.ov.ok3378
  %loadtmp3385 = load i32, ptr %aim_dx, align 4
  %mul.ov.res3386 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp3385, i32 2)
  %mul.val3387 = extractvalue { i32, i1 } %mul.ov.res3386, 0
  %mul.ov.flag3388 = extractvalue { i32, i1 } %mul.ov.res3386, 1
  br i1 %mul.ov.flag3388, label %mul.ov.fail3389, label %mul.ov.ok3390

mul.ov.fail3389:                                  ; preds = %add.ov.ok3384
  %329 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok3390:                                    ; preds = %add.ov.ok3384
  %add.ov.res3391 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3381, i32 %mul.val3387)
  %add.val3392 = extractvalue { i32, i1 } %add.ov.res3391, 0
  %add.ov.flag3393 = extractvalue { i32, i1 } %add.ov.res3391, 1
  br i1 %add.ov.flag3393, label %add.ov.fail3394, label %add.ov.ok3395

add.ov.fail3394:                                  ; preds = %mul.ov.ok3390
  %330 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3395:                                    ; preds = %mul.ov.ok3390
  %loadtmp3396 = load i32, ptr %sx, align 4
  %add.ov.res3397 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3392, i32 %loadtmp3396)
  %add.val3398 = extractvalue { i32, i1 } %add.ov.res3397, 0
  %add.ov.flag3399 = extractvalue { i32, i1 } %add.ov.res3397, 1
  br i1 %add.ov.flag3399, label %add.ov.fail3400, label %add.ov.ok3401

add.ov.fail3400:                                  ; preds = %add.ov.ok3395
  %331 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3401:                                    ; preds = %add.ov.ok3395
  %loadtmp3402 = load i32, ptr %py, align 4
  %add.ov.res3403 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3402, i32 16)
  %add.val3404 = extractvalue { i32, i1 } %add.ov.res3403, 0
  %add.ov.flag3405 = extractvalue { i32, i1 } %add.ov.res3403, 1
  br i1 %add.ov.flag3405, label %add.ov.fail3406, label %add.ov.ok3407

add.ov.fail3406:                                  ; preds = %add.ov.ok3401
  %332 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3407:                                    ; preds = %add.ov.ok3401
  %loadtmp3408 = load i32, ptr %aim_dy, align 4
  %mul.ov.res3409 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp3408, i32 2)
  %mul.val3410 = extractvalue { i32, i1 } %mul.ov.res3409, 0
  %mul.ov.flag3411 = extractvalue { i32, i1 } %mul.ov.res3409, 1
  br i1 %mul.ov.flag3411, label %mul.ov.fail3412, label %mul.ov.ok3413

mul.ov.fail3412:                                  ; preds = %add.ov.ok3407
  %333 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok3413:                                    ; preds = %add.ov.ok3407
  %add.ov.res3414 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3404, i32 %mul.val3410)
  %add.val3415 = extractvalue { i32, i1 } %add.ov.res3414, 0
  %add.ov.flag3416 = extractvalue { i32, i1 } %add.ov.res3414, 1
  br i1 %add.ov.flag3416, label %add.ov.fail3417, label %add.ov.ok3418

add.ov.fail3417:                                  ; preds = %mul.ov.ok3413
  %334 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3418:                                    ; preds = %mul.ov.ok3413
  %loadtmp3419 = load i32, ptr %sy, align 4
  %add.ov.res3420 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3415, i32 %loadtmp3419)
  %add.val3421 = extractvalue { i32, i1 } %add.ov.res3420, 0
  %add.ov.flag3422 = extractvalue { i32, i1 } %add.ov.res3420, 1
  br i1 %add.ov.flag3422, label %add.ov.fail3423, label %add.ov.ok3424

add.ov.fail3423:                                  ; preds = %add.ov.ok3418
  %335 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3424:                                    ; preds = %add.ov.ok3418
  %loadtmp3425 = load i32, ptr %c_gold, align 4
  call void @DrawLine(i32 %add.val3363, i32 %add.val3375, i32 %add.val3398, i32 %add.val3421, i32 %loadtmp3425)
  %loadtmp3426 = load i32, ptr %shield, align 4
  %sgt3427 = icmp sgt i32 %loadtmp3426, 0
  br i1 %sgt3427, label %if.then3428, label %if.end3429

if.then3428:                                      ; preds = %add.ov.ok3424
  %loadtmp3430 = load i32, ptr %px, align 4
  %add.ov.res3431 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3430, i32 16)
  %add.val3432 = extractvalue { i32, i1 } %add.ov.res3431, 0
  %add.ov.flag3433 = extractvalue { i32, i1 } %add.ov.res3431, 1
  br i1 %add.ov.flag3433, label %add.ov.fail3434, label %add.ov.ok3435

if.end3429:                                       ; preds = %add.ov.ok3453, %add.ov.ok3424
  store i32 0, ptr %db, align 4
  br label %while.cond3455

add.ov.fail3434:                                  ; preds = %if.then3428
  %336 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3435:                                    ; preds = %if.then3428
  %loadtmp3436 = load i32, ptr %sx, align 4
  %add.ov.res3437 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3432, i32 %loadtmp3436)
  %add.val3438 = extractvalue { i32, i1 } %add.ov.res3437, 0
  %add.ov.flag3439 = extractvalue { i32, i1 } %add.ov.res3437, 1
  br i1 %add.ov.flag3439, label %add.ov.fail3440, label %add.ov.ok3441

add.ov.fail3440:                                  ; preds = %add.ov.ok3435
  %337 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3441:                                    ; preds = %add.ov.ok3435
  %loadtmp3442 = load i32, ptr %py, align 4
  %add.ov.res3443 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3442, i32 16)
  %add.val3444 = extractvalue { i32, i1 } %add.ov.res3443, 0
  %add.ov.flag3445 = extractvalue { i32, i1 } %add.ov.res3443, 1
  br i1 %add.ov.flag3445, label %add.ov.fail3446, label %add.ov.ok3447

add.ov.fail3446:                                  ; preds = %add.ov.ok3441
  %338 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3447:                                    ; preds = %add.ov.ok3441
  %loadtmp3448 = load i32, ptr %sy, align 4
  %add.ov.res3449 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3444, i32 %loadtmp3448)
  %add.val3450 = extractvalue { i32, i1 } %add.ov.res3449, 0
  %add.ov.flag3451 = extractvalue { i32, i1 } %add.ov.res3449, 1
  br i1 %add.ov.flag3451, label %add.ov.fail3452, label %add.ov.ok3453

add.ov.fail3452:                                  ; preds = %add.ov.ok3447
  %339 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3453:                                    ; preds = %add.ov.ok3447
  %loadtmp3454 = load i32, ptr %c_cyan, align 4
  call void @DrawCircleLines(i32 %add.val3438, i32 %add.val3450, float 2.500000e+01, i32 %loadtmp3454)
  br label %if.end3429

while.cond3455:                                   ; preds = %add.ov.ok3589, %if.end3429
  %loadtmp3458 = load i32, ptr %db, align 4
  %loadtmp3459 = load i32, ptr %MAX_B, align 4
  %slt3460 = icmp slt i32 %loadtmp3458, %loadtmp3459
  br i1 %slt3460, label %while.body3456, label %while.exit3457

while.body3456:                                   ; preds = %while.cond3455
  %loadtmp3461 = load { ptr, i64, i64 }, ptr %balive, align 8
  %loadtmp3462 = load i32, ptr %db, align 4
  %sext3463 = sext i32 %loadtmp3462 to i64
  store { ptr, i64, i64 } %loadtmp3461, ptr %list.tmp3464, align 8
  %list.idx.len.ptr3465 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3464, i32 0, i32 1
  %list.idx.len3466 = load i64, ptr %list.idx.len.ptr3465, align 8
  %list.idx.neg3467 = icmp slt i64 %sext3463, 0
  %list.idx.oob3468 = icmp sge i64 %sext3463, %list.idx.len3466
  %list.idx.bad3469 = or i1 %list.idx.neg3467, %list.idx.oob3468
  br i1 %list.idx.bad3469, label %list.idx.fail3470, label %list.idx.ok3471

while.exit3457:                                   ; preds = %while.cond3455
  store i32 0, ptr %dp, align 4
  br label %while.cond3590

list.idx.fail3470:                                ; preds = %while.body3456
  %340 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3471:                                  ; preds = %while.body3456
  %list.data.ptr3472 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3464, i32 0, i32 0
  %list.data3473 = load ptr, ptr %list.data.ptr3472, align 8
  %list.elem.ptr3474 = getelementptr i32, ptr %list.data3473, i64 %sext3463
  %loadtmp3475 = load i32, ptr %list.elem.ptr3474, align 4
  %eq3476 = icmp eq i32 %loadtmp3475, 1
  br i1 %eq3476, label %if.then3477, label %if.end3478

if.then3477:                                      ; preds = %list.idx.ok3471
  %loadtmp3479 = load { ptr, i64, i64 }, ptr %bteam, align 8
  %loadtmp3480 = load i32, ptr %db, align 4
  %sext3481 = sext i32 %loadtmp3480 to i64
  store { ptr, i64, i64 } %loadtmp3479, ptr %list.tmp3482, align 8
  %list.idx.len.ptr3483 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3482, i32 0, i32 1
  %list.idx.len3484 = load i64, ptr %list.idx.len.ptr3483, align 8
  %list.idx.neg3485 = icmp slt i64 %sext3481, 0
  %list.idx.oob3486 = icmp sge i64 %sext3481, %list.idx.len3484
  %list.idx.bad3487 = or i1 %list.idx.neg3485, %list.idx.oob3486
  br i1 %list.idx.bad3487, label %list.idx.fail3488, label %list.idx.ok3489

if.end3478:                                       ; preds = %if.end3497, %list.idx.ok3471
  %loadtmp3584 = load i32, ptr %db, align 4
  %add.ov.res3585 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3584, i32 1)
  %add.val3586 = extractvalue { i32, i1 } %add.ov.res3585, 0
  %add.ov.flag3587 = extractvalue { i32, i1 } %add.ov.res3585, 1
  br i1 %add.ov.flag3587, label %add.ov.fail3588, label %add.ov.ok3589

list.idx.fail3488:                                ; preds = %if.then3477
  %341 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3489:                                  ; preds = %if.then3477
  %list.data.ptr3490 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3482, i32 0, i32 0
  %list.data3491 = load ptr, ptr %list.data.ptr3490, align 8
  %list.elem.ptr3492 = getelementptr i32, ptr %list.data3491, i64 %sext3481
  %loadtmp3493 = load i32, ptr %list.elem.ptr3492, align 4
  %eq3494 = icmp eq i32 %loadtmp3493, 0
  br i1 %eq3494, label %if.then3495, label %if.else3496

if.then3495:                                      ; preds = %list.idx.ok3489
  %loadtmp3498 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp3499 = load i32, ptr %db, align 4
  %sext3500 = sext i32 %loadtmp3499 to i64
  store { ptr, i64, i64 } %loadtmp3498, ptr %list.tmp3501, align 8
  %list.idx.len.ptr3502 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3501, i32 0, i32 1
  %list.idx.len3503 = load i64, ptr %list.idx.len.ptr3502, align 8
  %list.idx.neg3504 = icmp slt i64 %sext3500, 0
  %list.idx.oob3505 = icmp sge i64 %sext3500, %list.idx.len3503
  %list.idx.bad3506 = or i1 %list.idx.neg3504, %list.idx.oob3505
  br i1 %list.idx.bad3506, label %list.idx.fail3507, label %list.idx.ok3508

if.else3496:                                      ; preds = %list.idx.ok3489
  %loadtmp3541 = load { ptr, i64, i64 }, ptr %bx, align 8
  %loadtmp3542 = load i32, ptr %db, align 4
  %sext3543 = sext i32 %loadtmp3542 to i64
  store { ptr, i64, i64 } %loadtmp3541, ptr %list.tmp3544, align 8
  %list.idx.len.ptr3545 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3544, i32 0, i32 1
  %list.idx.len3546 = load i64, ptr %list.idx.len.ptr3545, align 8
  %list.idx.neg3547 = icmp slt i64 %sext3543, 0
  %list.idx.oob3548 = icmp sge i64 %sext3543, %list.idx.len3546
  %list.idx.bad3549 = or i1 %list.idx.neg3547, %list.idx.oob3548
  br i1 %list.idx.bad3549, label %list.idx.fail3550, label %list.idx.ok3551

if.end3497:                                       ; preds = %add.ov.ok3582, %add.ov.ok3539
  br label %if.end3478

list.idx.fail3507:                                ; preds = %if.then3495
  %342 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3508:                                  ; preds = %if.then3495
  %list.data.ptr3509 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3501, i32 0, i32 0
  %list.data3510 = load ptr, ptr %list.data.ptr3509, align 8
  %list.elem.ptr3511 = getelementptr i32, ptr %list.data3510, i64 %sext3500
  %loadtmp3512 = load i32, ptr %list.elem.ptr3511, align 4
  %loadtmp3513 = load i32, ptr %sx, align 4
  %add.ov.res3514 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3512, i32 %loadtmp3513)
  %add.val3515 = extractvalue { i32, i1 } %add.ov.res3514, 0
  %add.ov.flag3516 = extractvalue { i32, i1 } %add.ov.res3514, 1
  br i1 %add.ov.flag3516, label %add.ov.fail3517, label %add.ov.ok3518

add.ov.fail3517:                                  ; preds = %list.idx.ok3508
  %343 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3518:                                    ; preds = %list.idx.ok3508
  %loadtmp3519 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp3520 = load i32, ptr %db, align 4
  %sext3521 = sext i32 %loadtmp3520 to i64
  store { ptr, i64, i64 } %loadtmp3519, ptr %list.tmp3522, align 8
  %list.idx.len.ptr3523 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3522, i32 0, i32 1
  %list.idx.len3524 = load i64, ptr %list.idx.len.ptr3523, align 8
  %list.idx.neg3525 = icmp slt i64 %sext3521, 0
  %list.idx.oob3526 = icmp sge i64 %sext3521, %list.idx.len3524
  %list.idx.bad3527 = or i1 %list.idx.neg3525, %list.idx.oob3526
  br i1 %list.idx.bad3527, label %list.idx.fail3528, label %list.idx.ok3529

list.idx.fail3528:                                ; preds = %add.ov.ok3518
  %344 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3529:                                  ; preds = %add.ov.ok3518
  %list.data.ptr3530 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3522, i32 0, i32 0
  %list.data3531 = load ptr, ptr %list.data.ptr3530, align 8
  %list.elem.ptr3532 = getelementptr i32, ptr %list.data3531, i64 %sext3521
  %loadtmp3533 = load i32, ptr %list.elem.ptr3532, align 4
  %loadtmp3534 = load i32, ptr %sy, align 4
  %add.ov.res3535 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3533, i32 %loadtmp3534)
  %add.val3536 = extractvalue { i32, i1 } %add.ov.res3535, 0
  %add.ov.flag3537 = extractvalue { i32, i1 } %add.ov.res3535, 1
  br i1 %add.ov.flag3537, label %add.ov.fail3538, label %add.ov.ok3539

add.ov.fail3538:                                  ; preds = %list.idx.ok3529
  %345 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3539:                                    ; preds = %list.idx.ok3529
  %loadtmp3540 = load i32, ptr %c_gold, align 4
  call void @DrawCircle(i32 %add.val3515, i32 %add.val3536, float 5.000000e+00, i32 %loadtmp3540)
  br label %if.end3497

list.idx.fail3550:                                ; preds = %if.else3496
  %346 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3551:                                  ; preds = %if.else3496
  %list.data.ptr3552 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3544, i32 0, i32 0
  %list.data3553 = load ptr, ptr %list.data.ptr3552, align 8
  %list.elem.ptr3554 = getelementptr i32, ptr %list.data3553, i64 %sext3543
  %loadtmp3555 = load i32, ptr %list.elem.ptr3554, align 4
  %loadtmp3556 = load i32, ptr %sx, align 4
  %add.ov.res3557 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3555, i32 %loadtmp3556)
  %add.val3558 = extractvalue { i32, i1 } %add.ov.res3557, 0
  %add.ov.flag3559 = extractvalue { i32, i1 } %add.ov.res3557, 1
  br i1 %add.ov.flag3559, label %add.ov.fail3560, label %add.ov.ok3561

add.ov.fail3560:                                  ; preds = %list.idx.ok3551
  %347 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3561:                                    ; preds = %list.idx.ok3551
  %loadtmp3562 = load { ptr, i64, i64 }, ptr %by, align 8
  %loadtmp3563 = load i32, ptr %db, align 4
  %sext3564 = sext i32 %loadtmp3563 to i64
  store { ptr, i64, i64 } %loadtmp3562, ptr %list.tmp3565, align 8
  %list.idx.len.ptr3566 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3565, i32 0, i32 1
  %list.idx.len3567 = load i64, ptr %list.idx.len.ptr3566, align 8
  %list.idx.neg3568 = icmp slt i64 %sext3564, 0
  %list.idx.oob3569 = icmp sge i64 %sext3564, %list.idx.len3567
  %list.idx.bad3570 = or i1 %list.idx.neg3568, %list.idx.oob3569
  br i1 %list.idx.bad3570, label %list.idx.fail3571, label %list.idx.ok3572

list.idx.fail3571:                                ; preds = %add.ov.ok3561
  %348 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3572:                                  ; preds = %add.ov.ok3561
  %list.data.ptr3573 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3565, i32 0, i32 0
  %list.data3574 = load ptr, ptr %list.data.ptr3573, align 8
  %list.elem.ptr3575 = getelementptr i32, ptr %list.data3574, i64 %sext3564
  %loadtmp3576 = load i32, ptr %list.elem.ptr3575, align 4
  %loadtmp3577 = load i32, ptr %sy, align 4
  %add.ov.res3578 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3576, i32 %loadtmp3577)
  %add.val3579 = extractvalue { i32, i1 } %add.ov.res3578, 0
  %add.ov.flag3580 = extractvalue { i32, i1 } %add.ov.res3578, 1
  br i1 %add.ov.flag3580, label %add.ov.fail3581, label %add.ov.ok3582

add.ov.fail3581:                                  ; preds = %list.idx.ok3572
  %349 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3582:                                    ; preds = %list.idx.ok3572
  %loadtmp3583 = load i32, ptr %c_red, align 4
  call void @DrawCircle(i32 %add.val3558, i32 %add.val3579, float 5.000000e+00, i32 %loadtmp3583)
  br label %if.end3497

add.ov.fail3588:                                  ; preds = %if.end3478
  %350 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3589:                                    ; preds = %if.end3478
  store i32 %add.val3586, ptr %db, align 4
  br label %while.cond3455

while.cond3590:                                   ; preds = %add.ov.ok3676, %while.exit3457
  %loadtmp3593 = load i32, ptr %dp, align 4
  %loadtmp3594 = load i32, ptr %MAX_P, align 4
  %slt3595 = icmp slt i32 %loadtmp3593, %loadtmp3594
  br i1 %slt3595, label %while.body3591, label %while.exit3592

while.body3591:                                   ; preds = %while.cond3590
  %loadtmp3596 = load { ptr, i64, i64 }, ptr %plife, align 8
  %loadtmp3597 = load i32, ptr %dp, align 4
  %sext3598 = sext i32 %loadtmp3597 to i64
  store { ptr, i64, i64 } %loadtmp3596, ptr %list.tmp3599, align 8
  %list.idx.len.ptr3600 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3599, i32 0, i32 1
  %list.idx.len3601 = load i64, ptr %list.idx.len.ptr3600, align 8
  %list.idx.neg3602 = icmp slt i64 %sext3598, 0
  %list.idx.oob3603 = icmp sge i64 %sext3598, %list.idx.len3601
  %list.idx.bad3604 = or i1 %list.idx.neg3602, %list.idx.oob3603
  br i1 %list.idx.bad3604, label %list.idx.fail3605, label %list.idx.ok3606

while.exit3592:                                   ; preds = %while.cond3590
  %loadtmp3677 = load i32, ptr %MAX_E, align 4
  %calltmp3678 = call i32 @count_gt0(ptr %ehp, i32 %loadtmp3677)
  %loadtmp3679 = load i32, ptr %MAX_B, align 4
  %calltmp3680 = call i32 @count_gt0(ptr %balive, i32 %loadtmp3679)
  %add.ov.res3681 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %calltmp3678, i32 %calltmp3680)
  %add.val3682 = extractvalue { i32, i1 } %add.ov.res3681, 0
  %add.ov.flag3683 = extractvalue { i32, i1 } %add.ov.res3681, 1
  br i1 %add.ov.flag3683, label %add.ov.fail3684, label %add.ov.ok3685

list.idx.fail3605:                                ; preds = %while.body3591
  %351 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3606:                                  ; preds = %while.body3591
  %list.data.ptr3607 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3599, i32 0, i32 0
  %list.data3608 = load ptr, ptr %list.data.ptr3607, align 8
  %list.elem.ptr3609 = getelementptr i32, ptr %list.data3608, i64 %sext3598
  %loadtmp3610 = load i32, ptr %list.elem.ptr3609, align 4
  %sgt3611 = icmp sgt i32 %loadtmp3610, 0
  br i1 %sgt3611, label %if.then3612, label %if.end3613

if.then3612:                                      ; preds = %list.idx.ok3606
  %loadtmp3614 = load { ptr, i64, i64 }, ptr %ppx, align 8
  %loadtmp3615 = load i32, ptr %dp, align 4
  %sext3616 = sext i32 %loadtmp3615 to i64
  store { ptr, i64, i64 } %loadtmp3614, ptr %list.tmp3617, align 8
  %list.idx.len.ptr3618 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3617, i32 0, i32 1
  %list.idx.len3619 = load i64, ptr %list.idx.len.ptr3618, align 8
  %list.idx.neg3620 = icmp slt i64 %sext3616, 0
  %list.idx.oob3621 = icmp sge i64 %sext3616, %list.idx.len3619
  %list.idx.bad3622 = or i1 %list.idx.neg3620, %list.idx.oob3621
  br i1 %list.idx.bad3622, label %list.idx.fail3623, label %list.idx.ok3624

if.end3613:                                       ; preds = %list.idx.ok3666, %list.idx.ok3606
  %loadtmp3671 = load i32, ptr %dp, align 4
  %add.ov.res3672 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3671, i32 1)
  %add.val3673 = extractvalue { i32, i1 } %add.ov.res3672, 0
  %add.ov.flag3674 = extractvalue { i32, i1 } %add.ov.res3672, 1
  br i1 %add.ov.flag3674, label %add.ov.fail3675, label %add.ov.ok3676

list.idx.fail3623:                                ; preds = %if.then3612
  %352 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3624:                                  ; preds = %if.then3612
  %list.data.ptr3625 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3617, i32 0, i32 0
  %list.data3626 = load ptr, ptr %list.data.ptr3625, align 8
  %list.elem.ptr3627 = getelementptr i32, ptr %list.data3626, i64 %sext3616
  %loadtmp3628 = load i32, ptr %list.elem.ptr3627, align 4
  %loadtmp3629 = load i32, ptr %sx, align 4
  %add.ov.res3630 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3628, i32 %loadtmp3629)
  %add.val3631 = extractvalue { i32, i1 } %add.ov.res3630, 0
  %add.ov.flag3632 = extractvalue { i32, i1 } %add.ov.res3630, 1
  br i1 %add.ov.flag3632, label %add.ov.fail3633, label %add.ov.ok3634

add.ov.fail3633:                                  ; preds = %list.idx.ok3624
  %353 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3634:                                    ; preds = %list.idx.ok3624
  %loadtmp3635 = load { ptr, i64, i64 }, ptr %ppy, align 8
  %loadtmp3636 = load i32, ptr %dp, align 4
  %sext3637 = sext i32 %loadtmp3636 to i64
  store { ptr, i64, i64 } %loadtmp3635, ptr %list.tmp3638, align 8
  %list.idx.len.ptr3639 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3638, i32 0, i32 1
  %list.idx.len3640 = load i64, ptr %list.idx.len.ptr3639, align 8
  %list.idx.neg3641 = icmp slt i64 %sext3637, 0
  %list.idx.oob3642 = icmp sge i64 %sext3637, %list.idx.len3640
  %list.idx.bad3643 = or i1 %list.idx.neg3641, %list.idx.oob3642
  br i1 %list.idx.bad3643, label %list.idx.fail3644, label %list.idx.ok3645

list.idx.fail3644:                                ; preds = %add.ov.ok3634
  %354 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3645:                                  ; preds = %add.ov.ok3634
  %list.data.ptr3646 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3638, i32 0, i32 0
  %list.data3647 = load ptr, ptr %list.data.ptr3646, align 8
  %list.elem.ptr3648 = getelementptr i32, ptr %list.data3647, i64 %sext3637
  %loadtmp3649 = load i32, ptr %list.elem.ptr3648, align 4
  %loadtmp3650 = load i32, ptr %sy, align 4
  %add.ov.res3651 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3649, i32 %loadtmp3650)
  %add.val3652 = extractvalue { i32, i1 } %add.ov.res3651, 0
  %add.ov.flag3653 = extractvalue { i32, i1 } %add.ov.res3651, 1
  br i1 %add.ov.flag3653, label %add.ov.fail3654, label %add.ov.ok3655

add.ov.fail3654:                                  ; preds = %list.idx.ok3645
  %355 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3655:                                    ; preds = %list.idx.ok3645
  %loadtmp3656 = load { ptr, i64, i64 }, ptr %pcol, align 8
  %loadtmp3657 = load i32, ptr %dp, align 4
  %sext3658 = sext i32 %loadtmp3657 to i64
  store { ptr, i64, i64 } %loadtmp3656, ptr %list.tmp3659, align 8
  %list.idx.len.ptr3660 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3659, i32 0, i32 1
  %list.idx.len3661 = load i64, ptr %list.idx.len.ptr3660, align 8
  %list.idx.neg3662 = icmp slt i64 %sext3658, 0
  %list.idx.oob3663 = icmp sge i64 %sext3658, %list.idx.len3661
  %list.idx.bad3664 = or i1 %list.idx.neg3662, %list.idx.oob3663
  br i1 %list.idx.bad3664, label %list.idx.fail3665, label %list.idx.ok3666

list.idx.fail3665:                                ; preds = %add.ov.ok3655
  %356 = call i32 @_write(i32 2, ptr @gstr.4, i32 46)
  call void @abort() #3
  unreachable

list.idx.ok3666:                                  ; preds = %add.ov.ok3655
  %list.data.ptr3667 = getelementptr inbounds { ptr, i64, i64 }, ptr %list.tmp3659, i32 0, i32 0
  %list.data3668 = load ptr, ptr %list.data.ptr3667, align 8
  %list.elem.ptr3669 = getelementptr i32, ptr %list.data3668, i64 %sext3658
  %loadtmp3670 = load i32, ptr %list.elem.ptr3669, align 4
  call void @DrawRectangle(i32 %add.val3631, i32 %add.val3652, i32 5, i32 5, i32 %loadtmp3670)
  br label %if.end3613

add.ov.fail3675:                                  ; preds = %if.end3613
  %357 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3676:                                    ; preds = %if.end3613
  store i32 %add.val3673, ptr %dp, align 4
  br label %while.cond3590

add.ov.fail3684:                                  ; preds = %while.exit3592
  %358 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3685:                                    ; preds = %while.exit3592
  %loadtmp3686 = load i32, ptr %MAX_P, align 4
  %calltmp3687 = call i32 @count_gt0(ptr %plife, i32 %loadtmp3686)
  %add.ov.res3688 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3682, i32 %calltmp3687)
  %add.val3689 = extractvalue { i32, i1 } %add.ov.res3688, 0
  %add.ov.flag3690 = extractvalue { i32, i1 } %add.ov.res3688, 1
  br i1 %add.ov.flag3690, label %add.ov.fail3691, label %add.ov.ok3692

add.ov.fail3691:                                  ; preds = %add.ov.ok3685
  %359 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3692:                                    ; preds = %add.ov.ok3685
  store i32 %add.val3689, ptr %total_act, align 4
  %loadtmp3693 = load i32, ptr %W, align 4
  %loadtmp3694 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 0, i32 0, i32 %loadtmp3693, i32 56, i32 %loadtmp3694)
  %loadtmp3695 = load i32, ptr %W, align 4
  %loadtmp3696 = load i32, ptr %c_cyan, align 4
  call void @DrawLine(i32 0, i32 56, i32 %loadtmp3695, i32 56, i32 %loadtmp3696)
  %loadtmp3697 = load i32, ptr %c_cyan, align 4
  call void @DrawText(ptr @gstr.12, i32 16, i32 16, i32 22, i32 %loadtmp3697)
  %loadtmp3698 = load i32, ptr %c_white, align 4
  call void @DrawText(ptr @gstr.13, i32 250, i32 19, i32 16, i32 %loadtmp3698)
  %loadtmp3699 = load i32, ptr %c_grid, align 4
  call void @DrawRectangle(i32 278, i32 19, i32 130, i32 18, i32 %loadtmp3699)
  %loadtmp3700 = load i32, ptr %php, align 4
  %mul.ov.res3701 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp3700, i32 130)
  %mul.val3702 = extractvalue { i32, i1 } %mul.ov.res3701, 0
  %mul.ov.flag3703 = extractvalue { i32, i1 } %mul.ov.res3701, 1
  br i1 %mul.ov.flag3703, label %mul.ov.fail3704, label %mul.ov.ok3705

mul.ov.fail3704:                                  ; preds = %add.ov.ok3692
  %360 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok3705:                                    ; preds = %add.ov.ok3692
  %div.ismin3706 = icmp eq i32 %mul.val3702, -2147483648
  %div.ov3707 = and i1 %div.ismin3706, false
  %div.bad3708 = or i1 false, %div.ov3707
  br i1 %div.bad3708, label %div.fail3709, label %div.ok3710

div.fail3709:                                     ; preds = %mul.ov.ok3705
  %361 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok3710:                                       ; preds = %mul.ov.ok3705
  %sdiv3711 = sdiv i32 %mul.val3702, 100
  %loadtmp3712 = load i32, ptr %c_grn, align 4
  call void @DrawRectangle(i32 278, i32 19, i32 %sdiv3711, i32 18, i32 %loadtmp3712)
  %loadtmp3713 = load i32, ptr %c_white, align 4
  call void @DrawRectangleLines(i32 278, i32 19, i32 130, i32 18, i32 %loadtmp3713)
  %loadtmp3714 = load i32, ptr %c_cyan, align 4
  call void @DrawText(ptr @gstr.14, i32 428, i32 19, i32 16, i32 %loadtmp3714)
  %loadtmp3715 = load i32, ptr %c_grid, align 4
  call void @DrawRectangle(i32 476, i32 20, i32 80, i32 16, i32 %loadtmp3715)
  %loadtmp3716 = load i32, ptr %dash_cd, align 4
  %sub.ov.res3717 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 90, i32 %loadtmp3716)
  %sub.val3718 = extractvalue { i32, i1 } %sub.ov.res3717, 0
  %sub.ov.flag3719 = extractvalue { i32, i1 } %sub.ov.res3717, 1
  br i1 %sub.ov.flag3719, label %sub.ov.fail3720, label %sub.ov.ok3721

sub.ov.fail3720:                                  ; preds = %div.ok3710
  %362 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok3721:                                    ; preds = %div.ok3710
  %mul.ov.res3722 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %sub.val3718, i32 80)
  %mul.val3723 = extractvalue { i32, i1 } %mul.ov.res3722, 0
  %mul.ov.flag3724 = extractvalue { i32, i1 } %mul.ov.res3722, 1
  br i1 %mul.ov.flag3724, label %mul.ov.fail3725, label %mul.ov.ok3726

mul.ov.fail3725:                                  ; preds = %sub.ov.ok3721
  %363 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok3726:                                    ; preds = %sub.ov.ok3721
  %div.ismin3727 = icmp eq i32 %mul.val3723, -2147483648
  %div.ov3728 = and i1 %div.ismin3727, false
  %div.bad3729 = or i1 false, %div.ov3728
  br i1 %div.bad3729, label %div.fail3730, label %div.ok3731

div.fail3730:                                     ; preds = %mul.ov.ok3726
  %364 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok3731:                                       ; preds = %mul.ov.ok3726
  %sdiv3732 = sdiv i32 %mul.val3723, 90
  %loadtmp3733 = load i32, ptr %c_cyan, align 4
  call void @DrawRectangle(i32 476, i32 20, i32 %sdiv3732, i32 16, i32 %loadtmp3733)
  %loadtmp3734 = load i32, ptr %c_dim, align 4
  call void @DrawRectangleLines(i32 476, i32 20, i32 80, i32 16, i32 %loadtmp3734)
  %loadtmp3735 = load i32, ptr %c_gold, align 4
  call void @DrawText(ptr @gstr.15, i32 576, i32 19, i32 16, i32 %loadtmp3735)
  %loadtmp3736 = load i32, ptr %c_grid, align 4
  call void @DrawRectangle(i32 618, i32 20, i32 130, i32 16, i32 %loadtmp3736)
  %loadtmp3737 = load i32, ptr %total_act, align 4
  %mul.ov.res3738 = call { i32, i1 } @llvm.smul.with.overflow.i32(i32 %loadtmp3737, i32 130)
  %mul.val3739 = extractvalue { i32, i1 } %mul.ov.res3738, 0
  %mul.ov.flag3740 = extractvalue { i32, i1 } %mul.ov.res3738, 1
  br i1 %mul.ov.flag3740, label %mul.ov.fail3741, label %mul.ov.ok3742

mul.ov.fail3741:                                  ; preds = %div.ok3731
  %365 = call i32 @_write(i32 2, ptr @gstr, i32 53)
  call void @abort() #3
  unreachable

mul.ov.ok3742:                                    ; preds = %div.ok3731
  %loadtmp3743 = load i32, ptr %MAX_E, align 4
  %loadtmp3744 = load i32, ptr %MAX_B, align 4
  %add.ov.res3745 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp3743, i32 %loadtmp3744)
  %add.val3746 = extractvalue { i32, i1 } %add.ov.res3745, 0
  %add.ov.flag3747 = extractvalue { i32, i1 } %add.ov.res3745, 1
  br i1 %add.ov.flag3747, label %add.ov.fail3748, label %add.ov.ok3749

add.ov.fail3748:                                  ; preds = %mul.ov.ok3742
  %366 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3749:                                    ; preds = %mul.ov.ok3742
  %loadtmp3750 = load i32, ptr %MAX_P, align 4
  %add.ov.res3751 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val3746, i32 %loadtmp3750)
  %add.val3752 = extractvalue { i32, i1 } %add.ov.res3751, 0
  %add.ov.flag3753 = extractvalue { i32, i1 } %add.ov.res3751, 1
  br i1 %add.ov.flag3753, label %add.ov.fail3754, label %add.ov.ok3755

add.ov.fail3754:                                  ; preds = %add.ov.ok3749
  %367 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok3755:                                    ; preds = %add.ov.ok3749
  %div.iszero3756 = icmp eq i32 %add.val3752, 0
  %div.ismin3757 = icmp eq i32 %mul.val3739, -2147483648
  %div.isneg13758 = icmp eq i32 %add.val3752, -1
  %div.ov3759 = and i1 %div.ismin3757, %div.isneg13758
  %div.bad3760 = or i1 %div.iszero3756, %div.ov3759
  br i1 %div.bad3760, label %div.fail3761, label %div.ok3762

div.fail3761:                                     ; preds = %add.ov.ok3755
  %368 = call i32 @_write(i32 2, ptr @gstr.6, i32 67)
  call void @abort() #3
  unreachable

div.ok3762:                                       ; preds = %add.ov.ok3755
  %sdiv3763 = sdiv i32 %mul.val3739, %add.val3752
  %calltmp3764 = call i32 @clamp_i(i32 %sdiv3763, i32 0, i32 130)
  %loadtmp3765 = load i32, ptr %c_gold, align 4
  call void @DrawRectangle(i32 618, i32 20, i32 %calltmp3764, i32 16, i32 %loadtmp3765)
  %loadtmp3766 = load i32, ptr %c_dim, align 4
  call void @DrawRectangleLines(i32 618, i32 20, i32 130, i32 16, i32 %loadtmp3766)
  %loadtmp3767 = load i32, ptr %c_dim, align 4
  call void @DrawText(ptr @gstr.16, i32 765, i32 20, i32 14, i32 %loadtmp3767)
  call void @DrawFPS(i32 940, i32 18)
  %loadtmp3768 = load i32, ptr %state, align 4
  %eq3769 = icmp eq i32 %loadtmp3768, 0
  br i1 %eq3769, label %if.then3770, label %if.else3771

if.then3770:                                      ; preds = %div.ok3762
  %loadtmp3773 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 212, i32 180, i32 600, i32 270, i32 %loadtmp3773)
  %loadtmp3774 = load i32, ptr %c_cyan, align 4
  call void @DrawRectangleLines(i32 212, i32 180, i32 600, i32 270, i32 %loadtmp3774)
  %loadtmp3775 = load i32, ptr %c_cyan, align 4
  call void @DrawText(ptr @gstr.12, i32 300, i32 220, i32 44, i32 %loadtmp3775)
  %loadtmp3776 = load i32, ptr %c_gold, align 4
  call void @DrawText(ptr @gstr.17, i32 255, i32 282, i32 15, i32 %loadtmp3776)
  %loadtmp3777 = load i32, ptr %c_white, align 4
  call void @DrawText(ptr @gstr.18, i32 255, i32 326, i32 15, i32 %loadtmp3777)
  %loadtmp3778 = load i32, ptr %c_grn, align 4
  call void @DrawText(ptr @gstr.19, i32 335, i32 390, i32 20, i32 %loadtmp3778)
  br label %if.end3772

if.else3771:                                      ; preds = %div.ok3762
  %loadtmp3779 = load i32, ptr %state, align 4
  %eq3780 = icmp eq i32 %loadtmp3779, 2
  br i1 %eq3780, label %if.then3781, label %if.else3782

if.end3772:                                       ; preds = %if.end3783, %if.then3770
  call void @EndDrawing()
  br label %while.cond92

if.then3781:                                      ; preds = %if.else3771
  %loadtmp3784 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 372, i32 260, i32 280, i32 120, i32 %loadtmp3784)
  %loadtmp3785 = load i32, ptr %c_gold, align 4
  call void @DrawRectangleLines(i32 372, i32 260, i32 280, i32 120, i32 %loadtmp3785)
  %loadtmp3786 = load i32, ptr %c_gold, align 4
  call void @DrawText(ptr @gstr.20, i32 438, i32 290, i32 36, i32 %loadtmp3786)
  %loadtmp3787 = load i32, ptr %c_white, align 4
  call void @DrawText(ptr @gstr.21, i32 418, i32 340, i32 16, i32 %loadtmp3787)
  br label %if.end3783

if.else3782:                                      ; preds = %if.else3771
  %loadtmp3788 = load i32, ptr %state, align 4
  %eq3789 = icmp eq i32 %loadtmp3788, 3
  br i1 %eq3789, label %if.then3790, label %if.end3791

if.end3783:                                       ; preds = %if.end3791, %if.then3781
  br label %if.end3772

if.then3790:                                      ; preds = %if.else3782
  %loadtmp3792 = load i32, ptr %c_hud, align 4
  call void @DrawRectangle(i32 292, i32 220, i32 440, i32 180, i32 %loadtmp3792)
  %loadtmp3793 = load i32, ptr %c_red, align 4
  call void @DrawRectangleLines(i32 292, i32 220, i32 440, i32 180, i32 %loadtmp3793)
  %loadtmp3794 = load i32, ptr %c_red, align 4
  call void @DrawText(ptr @gstr.22, i32 392, i32 255, i32 40, i32 %loadtmp3794)
  %loadtmp3795 = load i32, ptr %c_white, align 4
  call void @DrawText(ptr @gstr.23, i32 348, i32 335, i32 18, i32 %loadtmp3795)
  br label %if.end3791

if.end3791:                                       ; preds = %if.then3790, %if.else3782
  br label %if.end3783

retdrop.free:                                     ; preds = %while.exit94
  call void @free(ptr %retdrop.data)
  store ptr null, ptr %retdrop.data.ptr, align 8
  store i64 0, ptr %retdrop.len.ptr, align 8
  store i64 0, ptr %retdrop.cap.ptr, align 8
  br label %retdrop.done

retdrop.done:                                     ; preds = %retdrop.free, %while.exit94
  %retdrop.data.ptr3796 = getelementptr inbounds { ptr, i64, i64 }, ptr %ecd, i32 0, i32 0
  %retdrop.len.ptr3797 = getelementptr inbounds { ptr, i64, i64 }, ptr %ecd, i32 0, i32 1
  %retdrop.cap.ptr3798 = getelementptr inbounds { ptr, i64, i64 }, ptr %ecd, i32 0, i32 2
  %retdrop.data3799 = load ptr, ptr %retdrop.data.ptr3796, align 8
  %retdrop.isnull3800 = icmp eq ptr %retdrop.data3799, null
  br i1 %retdrop.isnull3800, label %retdrop.done3802, label %retdrop.free3801

retdrop.free3801:                                 ; preds = %retdrop.done
  call void @free(ptr %retdrop.data3799)
  store ptr null, ptr %retdrop.data.ptr3796, align 8
  store i64 0, ptr %retdrop.len.ptr3797, align 8
  store i64 0, ptr %retdrop.cap.ptr3798, align 8
  br label %retdrop.done3802

retdrop.done3802:                                 ; preds = %retdrop.free3801, %retdrop.done
  %retdrop.data.ptr3803 = getelementptr inbounds { ptr, i64, i64 }, ptr %ehp, i32 0, i32 0
  %retdrop.len.ptr3804 = getelementptr inbounds { ptr, i64, i64 }, ptr %ehp, i32 0, i32 1
  %retdrop.cap.ptr3805 = getelementptr inbounds { ptr, i64, i64 }, ptr %ehp, i32 0, i32 2
  %retdrop.data3806 = load ptr, ptr %retdrop.data.ptr3803, align 8
  %retdrop.isnull3807 = icmp eq ptr %retdrop.data3806, null
  br i1 %retdrop.isnull3807, label %retdrop.done3809, label %retdrop.free3808

retdrop.free3808:                                 ; preds = %retdrop.done3802
  call void @free(ptr %retdrop.data3806)
  store ptr null, ptr %retdrop.data.ptr3803, align 8
  store i64 0, ptr %retdrop.len.ptr3804, align 8
  store i64 0, ptr %retdrop.cap.ptr3805, align 8
  br label %retdrop.done3809

retdrop.done3809:                                 ; preds = %retdrop.free3808, %retdrop.done3802
  %retdrop.data.ptr3810 = getelementptr inbounds { ptr, i64, i64 }, ptr %ey, i32 0, i32 0
  %retdrop.len.ptr3811 = getelementptr inbounds { ptr, i64, i64 }, ptr %ey, i32 0, i32 1
  %retdrop.cap.ptr3812 = getelementptr inbounds { ptr, i64, i64 }, ptr %ey, i32 0, i32 2
  %retdrop.data3813 = load ptr, ptr %retdrop.data.ptr3810, align 8
  %retdrop.isnull3814 = icmp eq ptr %retdrop.data3813, null
  br i1 %retdrop.isnull3814, label %retdrop.done3816, label %retdrop.free3815

retdrop.free3815:                                 ; preds = %retdrop.done3809
  call void @free(ptr %retdrop.data3813)
  store ptr null, ptr %retdrop.data.ptr3810, align 8
  store i64 0, ptr %retdrop.len.ptr3811, align 8
  store i64 0, ptr %retdrop.cap.ptr3812, align 8
  br label %retdrop.done3816

retdrop.done3816:                                 ; preds = %retdrop.free3815, %retdrop.done3809
  %retdrop.data.ptr3817 = getelementptr inbounds { ptr, i64, i64 }, ptr %bteam, i32 0, i32 0
  %retdrop.len.ptr3818 = getelementptr inbounds { ptr, i64, i64 }, ptr %bteam, i32 0, i32 1
  %retdrop.cap.ptr3819 = getelementptr inbounds { ptr, i64, i64 }, ptr %bteam, i32 0, i32 2
  %retdrop.data3820 = load ptr, ptr %retdrop.data.ptr3817, align 8
  %retdrop.isnull3821 = icmp eq ptr %retdrop.data3820, null
  br i1 %retdrop.isnull3821, label %retdrop.done3823, label %retdrop.free3822

retdrop.free3822:                                 ; preds = %retdrop.done3816
  call void @free(ptr %retdrop.data3820)
  store ptr null, ptr %retdrop.data.ptr3817, align 8
  store i64 0, ptr %retdrop.len.ptr3818, align 8
  store i64 0, ptr %retdrop.cap.ptr3819, align 8
  br label %retdrop.done3823

retdrop.done3823:                                 ; preds = %retdrop.free3822, %retdrop.done3816
  %retdrop.data.ptr3824 = getelementptr inbounds { ptr, i64, i64 }, ptr %bvx, i32 0, i32 0
  %retdrop.len.ptr3825 = getelementptr inbounds { ptr, i64, i64 }, ptr %bvx, i32 0, i32 1
  %retdrop.cap.ptr3826 = getelementptr inbounds { ptr, i64, i64 }, ptr %bvx, i32 0, i32 2
  %retdrop.data3827 = load ptr, ptr %retdrop.data.ptr3824, align 8
  %retdrop.isnull3828 = icmp eq ptr %retdrop.data3827, null
  br i1 %retdrop.isnull3828, label %retdrop.done3830, label %retdrop.free3829

retdrop.free3829:                                 ; preds = %retdrop.done3823
  call void @free(ptr %retdrop.data3827)
  store ptr null, ptr %retdrop.data.ptr3824, align 8
  store i64 0, ptr %retdrop.len.ptr3825, align 8
  store i64 0, ptr %retdrop.cap.ptr3826, align 8
  br label %retdrop.done3830

retdrop.done3830:                                 ; preds = %retdrop.free3829, %retdrop.done3823
  %retdrop.data.ptr3831 = getelementptr inbounds { ptr, i64, i64 }, ptr %by, i32 0, i32 0
  %retdrop.len.ptr3832 = getelementptr inbounds { ptr, i64, i64 }, ptr %by, i32 0, i32 1
  %retdrop.cap.ptr3833 = getelementptr inbounds { ptr, i64, i64 }, ptr %by, i32 0, i32 2
  %retdrop.data3834 = load ptr, ptr %retdrop.data.ptr3831, align 8
  %retdrop.isnull3835 = icmp eq ptr %retdrop.data3834, null
  br i1 %retdrop.isnull3835, label %retdrop.done3837, label %retdrop.free3836

retdrop.free3836:                                 ; preds = %retdrop.done3830
  call void @free(ptr %retdrop.data3834)
  store ptr null, ptr %retdrop.data.ptr3831, align 8
  store i64 0, ptr %retdrop.len.ptr3832, align 8
  store i64 0, ptr %retdrop.cap.ptr3833, align 8
  br label %retdrop.done3837

retdrop.done3837:                                 ; preds = %retdrop.free3836, %retdrop.done3830
  %retdrop.data.ptr3838 = getelementptr inbounds { ptr, i64, i64 }, ptr %bx, i32 0, i32 0
  %retdrop.len.ptr3839 = getelementptr inbounds { ptr, i64, i64 }, ptr %bx, i32 0, i32 1
  %retdrop.cap.ptr3840 = getelementptr inbounds { ptr, i64, i64 }, ptr %bx, i32 0, i32 2
  %retdrop.data3841 = load ptr, ptr %retdrop.data.ptr3838, align 8
  %retdrop.isnull3842 = icmp eq ptr %retdrop.data3841, null
  br i1 %retdrop.isnull3842, label %retdrop.done3844, label %retdrop.free3843

retdrop.free3843:                                 ; preds = %retdrop.done3837
  call void @free(ptr %retdrop.data3841)
  store ptr null, ptr %retdrop.data.ptr3838, align 8
  store i64 0, ptr %retdrop.len.ptr3839, align 8
  store i64 0, ptr %retdrop.cap.ptr3840, align 8
  br label %retdrop.done3844

retdrop.done3844:                                 ; preds = %retdrop.free3843, %retdrop.done3837
  %retdrop.data.ptr3845 = getelementptr inbounds { ptr, i64, i64 }, ptr %emaxhp, i32 0, i32 0
  %retdrop.len.ptr3846 = getelementptr inbounds { ptr, i64, i64 }, ptr %emaxhp, i32 0, i32 1
  %retdrop.cap.ptr3847 = getelementptr inbounds { ptr, i64, i64 }, ptr %emaxhp, i32 0, i32 2
  %retdrop.data3848 = load ptr, ptr %retdrop.data.ptr3845, align 8
  %retdrop.isnull3849 = icmp eq ptr %retdrop.data3848, null
  br i1 %retdrop.isnull3849, label %retdrop.done3851, label %retdrop.free3850

retdrop.free3850:                                 ; preds = %retdrop.done3844
  call void @free(ptr %retdrop.data3848)
  store ptr null, ptr %retdrop.data.ptr3845, align 8
  store i64 0, ptr %retdrop.len.ptr3846, align 8
  store i64 0, ptr %retdrop.cap.ptr3847, align 8
  br label %retdrop.done3851

retdrop.done3851:                                 ; preds = %retdrop.free3850, %retdrop.done3844
  %retdrop.data.ptr3852 = getelementptr inbounds { ptr, i64, i64 }, ptr %sy_l, i32 0, i32 0
  %retdrop.len.ptr3853 = getelementptr inbounds { ptr, i64, i64 }, ptr %sy_l, i32 0, i32 1
  %retdrop.cap.ptr3854 = getelementptr inbounds { ptr, i64, i64 }, ptr %sy_l, i32 0, i32 2
  %retdrop.data3855 = load ptr, ptr %retdrop.data.ptr3852, align 8
  %retdrop.isnull3856 = icmp eq ptr %retdrop.data3855, null
  br i1 %retdrop.isnull3856, label %retdrop.done3858, label %retdrop.free3857

retdrop.free3857:                                 ; preds = %retdrop.done3851
  call void @free(ptr %retdrop.data3855)
  store ptr null, ptr %retdrop.data.ptr3852, align 8
  store i64 0, ptr %retdrop.len.ptr3853, align 8
  store i64 0, ptr %retdrop.cap.ptr3854, align 8
  br label %retdrop.done3858

retdrop.done3858:                                 ; preds = %retdrop.free3857, %retdrop.done3851
  %retdrop.data.ptr3859 = getelementptr inbounds { ptr, i64, i64 }, ptr %ex, i32 0, i32 0
  %retdrop.len.ptr3860 = getelementptr inbounds { ptr, i64, i64 }, ptr %ex, i32 0, i32 1
  %retdrop.cap.ptr3861 = getelementptr inbounds { ptr, i64, i64 }, ptr %ex, i32 0, i32 2
  %retdrop.data3862 = load ptr, ptr %retdrop.data.ptr3859, align 8
  %retdrop.isnull3863 = icmp eq ptr %retdrop.data3862, null
  br i1 %retdrop.isnull3863, label %retdrop.done3865, label %retdrop.free3864

retdrop.free3864:                                 ; preds = %retdrop.done3858
  call void @free(ptr %retdrop.data3862)
  store ptr null, ptr %retdrop.data.ptr3859, align 8
  store i64 0, ptr %retdrop.len.ptr3860, align 8
  store i64 0, ptr %retdrop.cap.ptr3861, align 8
  br label %retdrop.done3865

retdrop.done3865:                                 ; preds = %retdrop.free3864, %retdrop.done3858
  %retdrop.data.ptr3866 = getelementptr inbounds { ptr, i64, i64 }, ptr %balive, i32 0, i32 0
  %retdrop.len.ptr3867 = getelementptr inbounds { ptr, i64, i64 }, ptr %balive, i32 0, i32 1
  %retdrop.cap.ptr3868 = getelementptr inbounds { ptr, i64, i64 }, ptr %balive, i32 0, i32 2
  %retdrop.data3869 = load ptr, ptr %retdrop.data.ptr3866, align 8
  %retdrop.isnull3870 = icmp eq ptr %retdrop.data3869, null
  br i1 %retdrop.isnull3870, label %retdrop.done3872, label %retdrop.free3871

retdrop.free3871:                                 ; preds = %retdrop.done3865
  call void @free(ptr %retdrop.data3869)
  store ptr null, ptr %retdrop.data.ptr3866, align 8
  store i64 0, ptr %retdrop.len.ptr3867, align 8
  store i64 0, ptr %retdrop.cap.ptr3868, align 8
  br label %retdrop.done3872

retdrop.done3872:                                 ; preds = %retdrop.free3871, %retdrop.done3865
  %retdrop.data.ptr3873 = getelementptr inbounds { ptr, i64, i64 }, ptr %bvy, i32 0, i32 0
  %retdrop.len.ptr3874 = getelementptr inbounds { ptr, i64, i64 }, ptr %bvy, i32 0, i32 1
  %retdrop.cap.ptr3875 = getelementptr inbounds { ptr, i64, i64 }, ptr %bvy, i32 0, i32 2
  %retdrop.data3876 = load ptr, ptr %retdrop.data.ptr3873, align 8
  %retdrop.isnull3877 = icmp eq ptr %retdrop.data3876, null
  br i1 %retdrop.isnull3877, label %retdrop.done3879, label %retdrop.free3878

retdrop.free3878:                                 ; preds = %retdrop.done3872
  call void @free(ptr %retdrop.data3876)
  store ptr null, ptr %retdrop.data.ptr3873, align 8
  store i64 0, ptr %retdrop.len.ptr3874, align 8
  store i64 0, ptr %retdrop.cap.ptr3875, align 8
  br label %retdrop.done3879

retdrop.done3879:                                 ; preds = %retdrop.free3878, %retdrop.done3872
  %retdrop.data.ptr3880 = getelementptr inbounds { ptr, i64, i64 }, ptr %ppx, i32 0, i32 0
  %retdrop.len.ptr3881 = getelementptr inbounds { ptr, i64, i64 }, ptr %ppx, i32 0, i32 1
  %retdrop.cap.ptr3882 = getelementptr inbounds { ptr, i64, i64 }, ptr %ppx, i32 0, i32 2
  %retdrop.data3883 = load ptr, ptr %retdrop.data.ptr3880, align 8
  %retdrop.isnull3884 = icmp eq ptr %retdrop.data3883, null
  br i1 %retdrop.isnull3884, label %retdrop.done3886, label %retdrop.free3885

retdrop.free3885:                                 ; preds = %retdrop.done3879
  call void @free(ptr %retdrop.data3883)
  store ptr null, ptr %retdrop.data.ptr3880, align 8
  store i64 0, ptr %retdrop.len.ptr3881, align 8
  store i64 0, ptr %retdrop.cap.ptr3882, align 8
  br label %retdrop.done3886

retdrop.done3886:                                 ; preds = %retdrop.free3885, %retdrop.done3879
  %retdrop.data.ptr3887 = getelementptr inbounds { ptr, i64, i64 }, ptr %ppy, i32 0, i32 0
  %retdrop.len.ptr3888 = getelementptr inbounds { ptr, i64, i64 }, ptr %ppy, i32 0, i32 1
  %retdrop.cap.ptr3889 = getelementptr inbounds { ptr, i64, i64 }, ptr %ppy, i32 0, i32 2
  %retdrop.data3890 = load ptr, ptr %retdrop.data.ptr3887, align 8
  %retdrop.isnull3891 = icmp eq ptr %retdrop.data3890, null
  br i1 %retdrop.isnull3891, label %retdrop.done3893, label %retdrop.free3892

retdrop.free3892:                                 ; preds = %retdrop.done3886
  call void @free(ptr %retdrop.data3890)
  store ptr null, ptr %retdrop.data.ptr3887, align 8
  store i64 0, ptr %retdrop.len.ptr3888, align 8
  store i64 0, ptr %retdrop.cap.ptr3889, align 8
  br label %retdrop.done3893

retdrop.done3893:                                 ; preds = %retdrop.free3892, %retdrop.done3886
  %retdrop.data.ptr3894 = getelementptr inbounds { ptr, i64, i64 }, ptr %pvx, i32 0, i32 0
  %retdrop.len.ptr3895 = getelementptr inbounds { ptr, i64, i64 }, ptr %pvx, i32 0, i32 1
  %retdrop.cap.ptr3896 = getelementptr inbounds { ptr, i64, i64 }, ptr %pvx, i32 0, i32 2
  %retdrop.data3897 = load ptr, ptr %retdrop.data.ptr3894, align 8
  %retdrop.isnull3898 = icmp eq ptr %retdrop.data3897, null
  br i1 %retdrop.isnull3898, label %retdrop.done3900, label %retdrop.free3899

retdrop.free3899:                                 ; preds = %retdrop.done3893
  call void @free(ptr %retdrop.data3897)
  store ptr null, ptr %retdrop.data.ptr3894, align 8
  store i64 0, ptr %retdrop.len.ptr3895, align 8
  store i64 0, ptr %retdrop.cap.ptr3896, align 8
  br label %retdrop.done3900

retdrop.done3900:                                 ; preds = %retdrop.free3899, %retdrop.done3893
  %retdrop.data.ptr3901 = getelementptr inbounds { ptr, i64, i64 }, ptr %pvy, i32 0, i32 0
  %retdrop.len.ptr3902 = getelementptr inbounds { ptr, i64, i64 }, ptr %pvy, i32 0, i32 1
  %retdrop.cap.ptr3903 = getelementptr inbounds { ptr, i64, i64 }, ptr %pvy, i32 0, i32 2
  %retdrop.data3904 = load ptr, ptr %retdrop.data.ptr3901, align 8
  %retdrop.isnull3905 = icmp eq ptr %retdrop.data3904, null
  br i1 %retdrop.isnull3905, label %retdrop.done3907, label %retdrop.free3906

retdrop.free3906:                                 ; preds = %retdrop.done3900
  call void @free(ptr %retdrop.data3904)
  store ptr null, ptr %retdrop.data.ptr3901, align 8
  store i64 0, ptr %retdrop.len.ptr3902, align 8
  store i64 0, ptr %retdrop.cap.ptr3903, align 8
  br label %retdrop.done3907

retdrop.done3907:                                 ; preds = %retdrop.free3906, %retdrop.done3900
  %retdrop.data.ptr3908 = getelementptr inbounds { ptr, i64, i64 }, ptr %pcol, i32 0, i32 0
  %retdrop.len.ptr3909 = getelementptr inbounds { ptr, i64, i64 }, ptr %pcol, i32 0, i32 1
  %retdrop.cap.ptr3910 = getelementptr inbounds { ptr, i64, i64 }, ptr %pcol, i32 0, i32 2
  %retdrop.data3911 = load ptr, ptr %retdrop.data.ptr3908, align 8
  %retdrop.isnull3912 = icmp eq ptr %retdrop.data3911, null
  br i1 %retdrop.isnull3912, label %retdrop.done3914, label %retdrop.free3913

retdrop.free3913:                                 ; preds = %retdrop.done3907
  call void @free(ptr %retdrop.data3911)
  store ptr null, ptr %retdrop.data.ptr3908, align 8
  store i64 0, ptr %retdrop.len.ptr3909, align 8
  store i64 0, ptr %retdrop.cap.ptr3910, align 8
  br label %retdrop.done3914

retdrop.done3914:                                 ; preds = %retdrop.free3913, %retdrop.done3907
  %retdrop.data.ptr3915 = getelementptr inbounds { ptr, i64, i64 }, ptr %plife, i32 0, i32 0
  %retdrop.len.ptr3916 = getelementptr inbounds { ptr, i64, i64 }, ptr %plife, i32 0, i32 1
  %retdrop.cap.ptr3917 = getelementptr inbounds { ptr, i64, i64 }, ptr %plife, i32 0, i32 2
  %retdrop.data3918 = load ptr, ptr %retdrop.data.ptr3915, align 8
  %retdrop.isnull3919 = icmp eq ptr %retdrop.data3918, null
  br i1 %retdrop.isnull3919, label %retdrop.done3921, label %retdrop.free3920

retdrop.free3920:                                 ; preds = %retdrop.done3914
  call void @free(ptr %retdrop.data3918)
  store ptr null, ptr %retdrop.data.ptr3915, align 8
  store i64 0, ptr %retdrop.len.ptr3916, align 8
  store i64 0, ptr %retdrop.cap.ptr3917, align 8
  br label %retdrop.done3921

retdrop.done3921:                                 ; preds = %retdrop.free3920, %retdrop.done3914
  %retdrop.data.ptr3922 = getelementptr inbounds { ptr, i64, i64 }, ptr %ss_l, i32 0, i32 0
  %retdrop.len.ptr3923 = getelementptr inbounds { ptr, i64, i64 }, ptr %ss_l, i32 0, i32 1
  %retdrop.cap.ptr3924 = getelementptr inbounds { ptr, i64, i64 }, ptr %ss_l, i32 0, i32 2
  %retdrop.data3925 = load ptr, ptr %retdrop.data.ptr3922, align 8
  %retdrop.isnull3926 = icmp eq ptr %retdrop.data3925, null
  br i1 %retdrop.isnull3926, label %retdrop.done3928, label %retdrop.free3927

retdrop.free3927:                                 ; preds = %retdrop.done3921
  call void @free(ptr %retdrop.data3925)
  store ptr null, ptr %retdrop.data.ptr3922, align 8
  store i64 0, ptr %retdrop.len.ptr3923, align 8
  store i64 0, ptr %retdrop.cap.ptr3924, align 8
  br label %retdrop.done3928

retdrop.done3928:                                 ; preds = %retdrop.free3927, %retdrop.done3921
  %retdrop.data.ptr3929 = getelementptr inbounds { ptr, i64, i64 }, ptr %sx_l, i32 0, i32 0
  %retdrop.len.ptr3930 = getelementptr inbounds { ptr, i64, i64 }, ptr %sx_l, i32 0, i32 1
  %retdrop.cap.ptr3931 = getelementptr inbounds { ptr, i64, i64 }, ptr %sx_l, i32 0, i32 2
  %retdrop.data3932 = load ptr, ptr %retdrop.data.ptr3929, align 8
  %retdrop.isnull3933 = icmp eq ptr %retdrop.data3932, null
  br i1 %retdrop.isnull3933, label %retdrop.done3935, label %retdrop.free3934

retdrop.free3934:                                 ; preds = %retdrop.done3928
  call void @free(ptr %retdrop.data3932)
  store ptr null, ptr %retdrop.data.ptr3929, align 8
  store i64 0, ptr %retdrop.len.ptr3930, align 8
  store i64 0, ptr %retdrop.cap.ptr3931, align 8
  br label %retdrop.done3935

retdrop.done3935:                                 ; preds = %retdrop.free3934, %retdrop.done3928
  ret i32 0

ret.dead:                                         ; No predecessors!
  unreachable
}

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.smul.with.overflow.i32(i32, i32) #2

declare i32 @_write(i32, ptr, i32)

declare void @abort()

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.sadd.with.overflow.i32(i32, i32) #2

; Function Attrs: nocallback nofree nosync nounwind speculatable willreturn memory(none)
declare { i32, i1 } @llvm.ssub.with.overflow.i32(i32, i32) #2

declare void @free(ptr)

declare ptr @realloc(ptr, i64)

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
