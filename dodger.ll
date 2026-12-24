; ModuleID = 'stobx_module'
source_filename = "stobx_module"
target datalayout = "e-m:w-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
target triple = "x86_64-pc-windows-gnu"

@gstr = private unnamed_addr constant [54 x i8] c"stobx runtime panic: integer multiplication overflow\0A\00"
@gstr.1 = private unnamed_addr constant [48 x i8] c"stobx runtime panic: integer addition overflow\0A\00"
@gstr.2 = private unnamed_addr constant [51 x i8] c"stobx runtime panic: integer subtraction overflow\0A\00"
@gstr.3 = private unnamed_addr constant [25 x i8] c"Stobx Dodger 2D (Raylib)\00"
@gstr.4 = private unnamed_addr constant [68 x i8] c"stobx runtime panic: division/remainder by zero or signed overflow\0A\00"
@gstr.5 = private unnamed_addr constant [31 x i8] c"STOBX DODGER 2D - ARROWS / A-D\00"
@gstr.6 = private unnamed_addr constant [28 x i8] c"GAME OVER! PRESS SPACE OR R\00"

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
declare void @DrawText(ptr, i32, i32, i32, i32) #0

; Function Attrs: sspstrong
declare zeroext i1 @IsKeyDown(i32) #0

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
define i1 @hit(i32 %px, i32 %py, i32 %pw, i32 %ph, i32 %mx, i32 %my, i32 %mw, i32 %mh) #0 {
entry:
  %mh.addr = alloca i32, align 4
  %mw.addr = alloca i32, align 4
  %my.addr = alloca i32, align 4
  %mx.addr = alloca i32, align 4
  %ph.addr = alloca i32, align 4
  %pw.addr = alloca i32, align 4
  %py.addr = alloca i32, align 4
  %px.addr = alloca i32, align 4
  store i32 %px, ptr %px.addr, align 4
  store i32 %py, ptr %py.addr, align 4
  store i32 %pw, ptr %pw.addr, align 4
  store i32 %ph, ptr %ph.addr, align 4
  store i32 %mx, ptr %mx.addr, align 4
  store i32 %my, ptr %my.addr, align 4
  store i32 %mw, ptr %mw.addr, align 4
  store i32 %mh, ptr %mh.addr, align 4
  %loadtmp = load i32, ptr %px.addr, align 4
  %loadtmp1 = load i32, ptr %mx.addr, align 4
  %loadtmp2 = load i32, ptr %mw.addr, align 4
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
  %loadtmp3 = load i32, ptr %px.addr, align 4
  %loadtmp4 = load i32, ptr %pw.addr, align 4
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
  %loadtmp10 = load i32, ptr %mx.addr, align 4
  %sgt = icmp sgt i32 %add.val6, %loadtmp10
  br label %land.end

land.rhs11:                                       ; preds = %land.end
  %loadtmp13 = load i32, ptr %py.addr, align 4
  %loadtmp14 = load i32, ptr %my.addr, align 4
  %loadtmp15 = load i32, ptr %mh.addr, align 4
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
  %loadtmp25 = load i32, ptr %py.addr, align 4
  %loadtmp26 = load i32, ptr %ph.addr, align 4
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
  %loadtmp32 = load i32, ptr %my.addr, align 4
  %sgt33 = icmp sgt i32 %add.val28, %loadtmp32
  br label %land.end24

ret.dead:                                         ; No predecessors!
  unreachable
}

define i32 @main() #1 {
entry:
  %spd = alloca i32, align 4
  %dead = alloca i1, align 1
  %score = alloca i32, align 4
  %m3y = alloca i32, align 4
  %m3x = alloca i32, align 4
  %m2y = alloca i32, align 4
  %m2x = alloca i32, align 4
  %m1y = alloca i32, align 4
  %m1x = alloca i32, align 4
  %ph = alloca i32, align 4
  %pw = alloca i32, align 4
  %py = alloca i32, align 4
  %px = alloca i32, align 4
  %c_red = alloca i32, align 4
  %c_white = alloca i32, align 4
  %c_m3 = alloca i32, align 4
  %c_m2 = alloca i32, align 4
  %c_m1 = alloca i32, align 4
  %c_player = alloca i32, align 4
  %bg = alloca i32, align 4
  %H = alloca i32, align 4
  %W = alloca i32, align 4
  store i32 800, ptr %W, align 4
  store i32 600, ptr %H, align 4
  %loadtmp = load i32, ptr %W, align 4
  %loadtmp1 = load i32, ptr %H, align 4
  call void @InitWindow(i32 %loadtmp, i32 %loadtmp1, ptr @gstr.3)
  call void @SetTargetFPS(i32 60)
  %calltmp = call i32 @rgba(i32 15, i32 20, i32 38, i32 255)
  store i32 %calltmp, ptr %bg, align 4
  %calltmp2 = call i32 @rgba(i32 0, i32 220, i32 255, i32 255)
  store i32 %calltmp2, ptr %c_player, align 4
  %calltmp3 = call i32 @rgba(i32 255, i32 70, i32 85, i32 255)
  store i32 %calltmp3, ptr %c_m1, align 4
  %calltmp4 = call i32 @rgba(i32 255, i32 165, i32 40, i32 255)
  store i32 %calltmp4, ptr %c_m2, align 4
  %calltmp5 = call i32 @rgba(i32 255, i32 230, i32 80, i32 255)
  store i32 %calltmp5, ptr %c_m3, align 4
  %calltmp6 = call i32 @rgba(i32 240, i32 245, i32 255, i32 255)
  store i32 %calltmp6, ptr %c_white, align 4
  %calltmp7 = call i32 @rgba(i32 255, i32 80, i32 90, i32 255)
  store i32 %calltmp7, ptr %c_red, align 4
  store i32 380, ptr %px, align 4
  store i32 520, ptr %py, align 4
  store i32 44, ptr %pw, align 4
  store i32 44, ptr %ph, align 4
  %loadtmp8 = load i32, ptr %W, align 4
  %sub.ov.res = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp8, i32 40)
  %sub.val = extractvalue { i32, i1 } %sub.ov.res, 0
  %sub.ov.flag = extractvalue { i32, i1 } %sub.ov.res, 1
  br i1 %sub.ov.flag, label %sub.ov.fail, label %sub.ov.ok

sub.ov.fail:                                      ; preds = %entry
  %0 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok:                                        ; preds = %entry
  %calltmp9 = call i32 @GetRandomValue(i32 0, i32 %sub.val)
  store i32 %calltmp9, ptr %m1x, align 4
  store i32 -60, ptr %m1y, align 4
  %loadtmp10 = load i32, ptr %W, align 4
  %sub.ov.res11 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp10, i32 40)
  %sub.val12 = extractvalue { i32, i1 } %sub.ov.res11, 0
  %sub.ov.flag13 = extractvalue { i32, i1 } %sub.ov.res11, 1
  br i1 %sub.ov.flag13, label %sub.ov.fail14, label %sub.ov.ok15

sub.ov.fail14:                                    ; preds = %sub.ov.ok
  %1 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok15:                                      ; preds = %sub.ov.ok
  %calltmp16 = call i32 @GetRandomValue(i32 0, i32 %sub.val12)
  store i32 %calltmp16, ptr %m2x, align 4
  store i32 -260, ptr %m2y, align 4
  %loadtmp17 = load i32, ptr %W, align 4
  %sub.ov.res18 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp17, i32 40)
  %sub.val19 = extractvalue { i32, i1 } %sub.ov.res18, 0
  %sub.ov.flag20 = extractvalue { i32, i1 } %sub.ov.res18, 1
  br i1 %sub.ov.flag20, label %sub.ov.fail21, label %sub.ov.ok22

sub.ov.fail21:                                    ; preds = %sub.ov.ok15
  %2 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok22:                                      ; preds = %sub.ov.ok15
  %calltmp23 = call i32 @GetRandomValue(i32 0, i32 %sub.val19)
  store i32 %calltmp23, ptr %m3x, align 4
  store i32 -460, ptr %m3y, align 4
  store i32 0, ptr %score, align 4
  store i1 false, ptr %dead, align 1
  br label %while.cond

while.cond:                                       ; preds = %if.end229, %sub.ov.ok22
  %calltmp24 = call i1 @WindowShouldClose()
  %eq = icmp eq i1 %calltmp24, false
  br i1 %eq, label %while.body, label %while.exit

while.body:                                       ; preds = %while.cond
  %loadtmp25 = load i1, ptr %dead, align 1
  %eq26 = icmp eq i1 %loadtmp25, false
  br i1 %eq26, label %if.then, label %if.else

while.exit:                                       ; preds = %while.cond
  call void @CloseWindow()
  ret i32 0

if.then:                                          ; preds = %while.body
  %calltmp27 = call i1 @IsKeyDown(i32 263)
  br i1 %calltmp27, label %lor.end, label %lor.rhs

if.else:                                          ; preds = %while.body
  %calltmp183 = call i1 @IsKeyDown(i32 32)
  br i1 %calltmp183, label %lor.end185, label %lor.rhs184

if.end:                                           ; preds = %if.end189, %if.end182
  call void @BeginDrawing()
  %loadtmp211 = load i32, ptr %bg, align 4
  call void @ClearBackground(i32 %loadtmp211)
  %loadtmp212 = load i32, ptr %px, align 4
  %loadtmp213 = load i32, ptr %py, align 4
  %loadtmp214 = load i32, ptr %pw, align 4
  %loadtmp215 = load i32, ptr %ph, align 4
  %loadtmp216 = load i32, ptr %c_player, align 4
  call void @DrawRectangle(i32 %loadtmp212, i32 %loadtmp213, i32 %loadtmp214, i32 %loadtmp215, i32 %loadtmp216)
  %loadtmp217 = load i32, ptr %m1x, align 4
  %loadtmp218 = load i32, ptr %m1y, align 4
  %loadtmp219 = load i32, ptr %c_m1, align 4
  call void @DrawRectangle(i32 %loadtmp217, i32 %loadtmp218, i32 38, i32 38, i32 %loadtmp219)
  %loadtmp220 = load i32, ptr %m2x, align 4
  %loadtmp221 = load i32, ptr %m2y, align 4
  %loadtmp222 = load i32, ptr %c_m2, align 4
  call void @DrawRectangle(i32 %loadtmp220, i32 %loadtmp221, i32 38, i32 38, i32 %loadtmp222)
  %loadtmp223 = load i32, ptr %m3x, align 4
  %loadtmp224 = load i32, ptr %m3y, align 4
  %loadtmp225 = load i32, ptr %c_m3, align 4
  call void @DrawRectangle(i32 %loadtmp223, i32 %loadtmp224, i32 38, i32 38, i32 %loadtmp225)
  %loadtmp226 = load i32, ptr %c_white, align 4
  call void @DrawText(ptr @gstr.5, i32 20, i32 18, i32 22, i32 %loadtmp226)
  %loadtmp227 = load i1, ptr %dead, align 1
  br i1 %loadtmp227, label %if.then228, label %if.end229

lor.rhs:                                          ; preds = %if.then
  %calltmp28 = call i1 @IsKeyDown(i32 65)
  br label %lor.end

lor.end:                                          ; preds = %lor.rhs, %if.then
  %lor.val = phi i1 [ true, %if.then ], [ %calltmp28, %lor.rhs ]
  br i1 %lor.val, label %if.then29, label %if.end30

if.then29:                                        ; preds = %lor.end
  %loadtmp31 = load i32, ptr %px, align 4
  %sub.ov.res32 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp31, i32 7)
  %sub.val33 = extractvalue { i32, i1 } %sub.ov.res32, 0
  %sub.ov.flag34 = extractvalue { i32, i1 } %sub.ov.res32, 1
  br i1 %sub.ov.flag34, label %sub.ov.fail35, label %sub.ov.ok36

if.end30:                                         ; preds = %sub.ov.ok36, %lor.end
  %calltmp37 = call i1 @IsKeyDown(i32 262)
  br i1 %calltmp37, label %lor.end39, label %lor.rhs38

sub.ov.fail35:                                    ; preds = %if.then29
  %3 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok36:                                      ; preds = %if.then29
  store i32 %sub.val33, ptr %px, align 4
  br label %if.end30

lor.rhs38:                                        ; preds = %if.end30
  %calltmp40 = call i1 @IsKeyDown(i32 68)
  br label %lor.end39

lor.end39:                                        ; preds = %lor.rhs38, %if.end30
  %lor.val41 = phi i1 [ true, %if.end30 ], [ %calltmp40, %lor.rhs38 ]
  br i1 %lor.val41, label %if.then42, label %if.end43

if.then42:                                        ; preds = %lor.end39
  %loadtmp44 = load i32, ptr %px, align 4
  %add.ov.res = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp44, i32 7)
  %add.val = extractvalue { i32, i1 } %add.ov.res, 0
  %add.ov.flag = extractvalue { i32, i1 } %add.ov.res, 1
  br i1 %add.ov.flag, label %add.ov.fail, label %add.ov.ok

if.end43:                                         ; preds = %add.ov.ok, %lor.end39
  %loadtmp45 = load i32, ptr %px, align 4
  %slt = icmp slt i32 %loadtmp45, 0
  br i1 %slt, label %if.then46, label %if.end47

add.ov.fail:                                      ; preds = %if.then42
  %4 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok:                                        ; preds = %if.then42
  store i32 %add.val, ptr %px, align 4
  br label %if.end43

if.then46:                                        ; preds = %if.end43
  store i32 0, ptr %px, align 4
  br label %if.end47

if.end47:                                         ; preds = %if.then46, %if.end43
  %loadtmp48 = load i32, ptr %px, align 4
  %loadtmp49 = load i32, ptr %W, align 4
  %loadtmp50 = load i32, ptr %pw, align 4
  %sub.ov.res51 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp49, i32 %loadtmp50)
  %sub.val52 = extractvalue { i32, i1 } %sub.ov.res51, 0
  %sub.ov.flag53 = extractvalue { i32, i1 } %sub.ov.res51, 1
  br i1 %sub.ov.flag53, label %sub.ov.fail54, label %sub.ov.ok55

sub.ov.fail54:                                    ; preds = %if.end47
  %5 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok55:                                      ; preds = %if.end47
  %sgt = icmp sgt i32 %loadtmp48, %sub.val52
  br i1 %sgt, label %if.then56, label %if.end57

if.then56:                                        ; preds = %sub.ov.ok55
  %loadtmp58 = load i32, ptr %W, align 4
  %loadtmp59 = load i32, ptr %pw, align 4
  %sub.ov.res60 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp58, i32 %loadtmp59)
  %sub.val61 = extractvalue { i32, i1 } %sub.ov.res60, 0
  %sub.ov.flag62 = extractvalue { i32, i1 } %sub.ov.res60, 1
  br i1 %sub.ov.flag62, label %sub.ov.fail63, label %sub.ov.ok64

if.end57:                                         ; preds = %sub.ov.ok64, %sub.ov.ok55
  %loadtmp65 = load i32, ptr %score, align 4
  %div.ismin = icmp eq i32 %loadtmp65, -2147483648
  %div.ov = and i1 %div.ismin, false
  %div.bad = or i1 false, %div.ov
  br i1 %div.bad, label %div.fail, label %div.ok

sub.ov.fail63:                                    ; preds = %if.then56
  %6 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok64:                                      ; preds = %if.then56
  store i32 %sub.val61, ptr %px, align 4
  br label %if.end57

div.fail:                                         ; preds = %if.end57
  %7 = call i32 @_write(i32 2, ptr @gstr.4, i32 67)
  call void @abort() #3
  unreachable

div.ok:                                           ; preds = %if.end57
  %sdiv = sdiv i32 %loadtmp65, 5
  %add.ov.res66 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 5, i32 %sdiv)
  %add.val67 = extractvalue { i32, i1 } %add.ov.res66, 0
  %add.ov.flag68 = extractvalue { i32, i1 } %add.ov.res66, 1
  br i1 %add.ov.flag68, label %add.ov.fail69, label %add.ov.ok70

add.ov.fail69:                                    ; preds = %div.ok
  %8 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok70:                                      ; preds = %div.ok
  store i32 %add.val67, ptr %spd, align 4
  %loadtmp71 = load i32, ptr %m1y, align 4
  %loadtmp72 = load i32, ptr %spd, align 4
  %add.ov.res73 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp71, i32 %loadtmp72)
  %add.val74 = extractvalue { i32, i1 } %add.ov.res73, 0
  %add.ov.flag75 = extractvalue { i32, i1 } %add.ov.res73, 1
  br i1 %add.ov.flag75, label %add.ov.fail76, label %add.ov.ok77

add.ov.fail76:                                    ; preds = %add.ov.ok70
  %9 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok77:                                      ; preds = %add.ov.ok70
  store i32 %add.val74, ptr %m1y, align 4
  %loadtmp78 = load i32, ptr %m2y, align 4
  %loadtmp79 = load i32, ptr %spd, align 4
  %add.ov.res80 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp78, i32 %loadtmp79)
  %add.val81 = extractvalue { i32, i1 } %add.ov.res80, 0
  %add.ov.flag82 = extractvalue { i32, i1 } %add.ov.res80, 1
  br i1 %add.ov.flag82, label %add.ov.fail83, label %add.ov.ok84

add.ov.fail83:                                    ; preds = %add.ov.ok77
  %10 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok84:                                      ; preds = %add.ov.ok77
  %add.ov.res85 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val81, i32 1)
  %add.val86 = extractvalue { i32, i1 } %add.ov.res85, 0
  %add.ov.flag87 = extractvalue { i32, i1 } %add.ov.res85, 1
  br i1 %add.ov.flag87, label %add.ov.fail88, label %add.ov.ok89

add.ov.fail88:                                    ; preds = %add.ov.ok84
  %11 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok89:                                      ; preds = %add.ov.ok84
  store i32 %add.val86, ptr %m2y, align 4
  %loadtmp90 = load i32, ptr %m3y, align 4
  %loadtmp91 = load i32, ptr %spd, align 4
  %add.ov.res92 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp90, i32 %loadtmp91)
  %add.val93 = extractvalue { i32, i1 } %add.ov.res92, 0
  %add.ov.flag94 = extractvalue { i32, i1 } %add.ov.res92, 1
  br i1 %add.ov.flag94, label %add.ov.fail95, label %add.ov.ok96

add.ov.fail95:                                    ; preds = %add.ov.ok89
  %12 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok96:                                      ; preds = %add.ov.ok89
  %add.ov.res97 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %add.val93, i32 2)
  %add.val98 = extractvalue { i32, i1 } %add.ov.res97, 0
  %add.ov.flag99 = extractvalue { i32, i1 } %add.ov.res97, 1
  br i1 %add.ov.flag99, label %add.ov.fail100, label %add.ov.ok101

add.ov.fail100:                                   ; preds = %add.ov.ok96
  %13 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok101:                                     ; preds = %add.ov.ok96
  store i32 %add.val98, ptr %m3y, align 4
  %loadtmp102 = load i32, ptr %m1y, align 4
  %loadtmp103 = load i32, ptr %H, align 4
  %sgt104 = icmp sgt i32 %loadtmp102, %loadtmp103
  br i1 %sgt104, label %if.then105, label %if.end106

if.then105:                                       ; preds = %add.ov.ok101
  store i32 -40, ptr %m1y, align 4
  %loadtmp107 = load i32, ptr %W, align 4
  %sub.ov.res108 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp107, i32 40)
  %sub.val109 = extractvalue { i32, i1 } %sub.ov.res108, 0
  %sub.ov.flag110 = extractvalue { i32, i1 } %sub.ov.res108, 1
  br i1 %sub.ov.flag110, label %sub.ov.fail111, label %sub.ov.ok112

if.end106:                                        ; preds = %add.ov.ok119, %add.ov.ok101
  %loadtmp120 = load i32, ptr %m2y, align 4
  %loadtmp121 = load i32, ptr %H, align 4
  %sgt122 = icmp sgt i32 %loadtmp120, %loadtmp121
  br i1 %sgt122, label %if.then123, label %if.end124

sub.ov.fail111:                                   ; preds = %if.then105
  %14 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok112:                                     ; preds = %if.then105
  %calltmp113 = call i32 @GetRandomValue(i32 0, i32 %sub.val109)
  store i32 %calltmp113, ptr %m1x, align 4
  %loadtmp114 = load i32, ptr %score, align 4
  %add.ov.res115 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp114, i32 1)
  %add.val116 = extractvalue { i32, i1 } %add.ov.res115, 0
  %add.ov.flag117 = extractvalue { i32, i1 } %add.ov.res115, 1
  br i1 %add.ov.flag117, label %add.ov.fail118, label %add.ov.ok119

add.ov.fail118:                                   ; preds = %sub.ov.ok112
  %15 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok119:                                     ; preds = %sub.ov.ok112
  store i32 %add.val116, ptr %score, align 4
  br label %if.end106

if.then123:                                       ; preds = %if.end106
  store i32 -40, ptr %m2y, align 4
  %loadtmp125 = load i32, ptr %W, align 4
  %sub.ov.res126 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp125, i32 40)
  %sub.val127 = extractvalue { i32, i1 } %sub.ov.res126, 0
  %sub.ov.flag128 = extractvalue { i32, i1 } %sub.ov.res126, 1
  br i1 %sub.ov.flag128, label %sub.ov.fail129, label %sub.ov.ok130

if.end124:                                        ; preds = %add.ov.ok137, %if.end106
  %loadtmp138 = load i32, ptr %m3y, align 4
  %loadtmp139 = load i32, ptr %H, align 4
  %sgt140 = icmp sgt i32 %loadtmp138, %loadtmp139
  br i1 %sgt140, label %if.then141, label %if.end142

sub.ov.fail129:                                   ; preds = %if.then123
  %16 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok130:                                     ; preds = %if.then123
  %calltmp131 = call i32 @GetRandomValue(i32 0, i32 %sub.val127)
  store i32 %calltmp131, ptr %m2x, align 4
  %loadtmp132 = load i32, ptr %score, align 4
  %add.ov.res133 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp132, i32 1)
  %add.val134 = extractvalue { i32, i1 } %add.ov.res133, 0
  %add.ov.flag135 = extractvalue { i32, i1 } %add.ov.res133, 1
  br i1 %add.ov.flag135, label %add.ov.fail136, label %add.ov.ok137

add.ov.fail136:                                   ; preds = %sub.ov.ok130
  %17 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok137:                                     ; preds = %sub.ov.ok130
  store i32 %add.val134, ptr %score, align 4
  br label %if.end124

if.then141:                                       ; preds = %if.end124
  store i32 -40, ptr %m3y, align 4
  %loadtmp143 = load i32, ptr %W, align 4
  %sub.ov.res144 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp143, i32 40)
  %sub.val145 = extractvalue { i32, i1 } %sub.ov.res144, 0
  %sub.ov.flag146 = extractvalue { i32, i1 } %sub.ov.res144, 1
  br i1 %sub.ov.flag146, label %sub.ov.fail147, label %sub.ov.ok148

if.end142:                                        ; preds = %add.ov.ok155, %if.end124
  %loadtmp156 = load i32, ptr %px, align 4
  %loadtmp157 = load i32, ptr %py, align 4
  %loadtmp158 = load i32, ptr %pw, align 4
  %loadtmp159 = load i32, ptr %ph, align 4
  %loadtmp160 = load i32, ptr %m1x, align 4
  %loadtmp161 = load i32, ptr %m1y, align 4
  %calltmp162 = call i1 @hit(i32 %loadtmp156, i32 %loadtmp157, i32 %loadtmp158, i32 %loadtmp159, i32 %loadtmp160, i32 %loadtmp161, i32 38, i32 38)
  br i1 %calltmp162, label %if.then163, label %if.end164

sub.ov.fail147:                                   ; preds = %if.then141
  %18 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok148:                                     ; preds = %if.then141
  %calltmp149 = call i32 @GetRandomValue(i32 0, i32 %sub.val145)
  store i32 %calltmp149, ptr %m3x, align 4
  %loadtmp150 = load i32, ptr %score, align 4
  %add.ov.res151 = call { i32, i1 } @llvm.sadd.with.overflow.i32(i32 %loadtmp150, i32 1)
  %add.val152 = extractvalue { i32, i1 } %add.ov.res151, 0
  %add.ov.flag153 = extractvalue { i32, i1 } %add.ov.res151, 1
  br i1 %add.ov.flag153, label %add.ov.fail154, label %add.ov.ok155

add.ov.fail154:                                   ; preds = %sub.ov.ok148
  %19 = call i32 @_write(i32 2, ptr @gstr.1, i32 47)
  call void @abort() #3
  unreachable

add.ov.ok155:                                     ; preds = %sub.ov.ok148
  store i32 %add.val152, ptr %score, align 4
  br label %if.end142

if.then163:                                       ; preds = %if.end142
  store i1 true, ptr %dead, align 1
  br label %if.end164

if.end164:                                        ; preds = %if.then163, %if.end142
  %loadtmp165 = load i32, ptr %px, align 4
  %loadtmp166 = load i32, ptr %py, align 4
  %loadtmp167 = load i32, ptr %pw, align 4
  %loadtmp168 = load i32, ptr %ph, align 4
  %loadtmp169 = load i32, ptr %m2x, align 4
  %loadtmp170 = load i32, ptr %m2y, align 4
  %calltmp171 = call i1 @hit(i32 %loadtmp165, i32 %loadtmp166, i32 %loadtmp167, i32 %loadtmp168, i32 %loadtmp169, i32 %loadtmp170, i32 38, i32 38)
  br i1 %calltmp171, label %if.then172, label %if.end173

if.then172:                                       ; preds = %if.end164
  store i1 true, ptr %dead, align 1
  br label %if.end173

if.end173:                                        ; preds = %if.then172, %if.end164
  %loadtmp174 = load i32, ptr %px, align 4
  %loadtmp175 = load i32, ptr %py, align 4
  %loadtmp176 = load i32, ptr %pw, align 4
  %loadtmp177 = load i32, ptr %ph, align 4
  %loadtmp178 = load i32, ptr %m3x, align 4
  %loadtmp179 = load i32, ptr %m3y, align 4
  %calltmp180 = call i1 @hit(i32 %loadtmp174, i32 %loadtmp175, i32 %loadtmp176, i32 %loadtmp177, i32 %loadtmp178, i32 %loadtmp179, i32 38, i32 38)
  br i1 %calltmp180, label %if.then181, label %if.end182

if.then181:                                       ; preds = %if.end173
  store i1 true, ptr %dead, align 1
  br label %if.end182

if.end182:                                        ; preds = %if.then181, %if.end173
  br label %if.end

lor.rhs184:                                       ; preds = %if.else
  %calltmp186 = call i1 @IsKeyDown(i32 82)
  br label %lor.end185

lor.end185:                                       ; preds = %lor.rhs184, %if.else
  %lor.val187 = phi i1 [ true, %if.else ], [ %calltmp186, %lor.rhs184 ]
  br i1 %lor.val187, label %if.then188, label %if.end189

if.then188:                                       ; preds = %lor.end185
  store i32 380, ptr %px, align 4
  store i32 -60, ptr %m1y, align 4
  %loadtmp190 = load i32, ptr %W, align 4
  %sub.ov.res191 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp190, i32 40)
  %sub.val192 = extractvalue { i32, i1 } %sub.ov.res191, 0
  %sub.ov.flag193 = extractvalue { i32, i1 } %sub.ov.res191, 1
  br i1 %sub.ov.flag193, label %sub.ov.fail194, label %sub.ov.ok195

if.end189:                                        ; preds = %sub.ov.ok209, %lor.end185
  br label %if.end

sub.ov.fail194:                                   ; preds = %if.then188
  %20 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok195:                                     ; preds = %if.then188
  %calltmp196 = call i32 @GetRandomValue(i32 0, i32 %sub.val192)
  store i32 %calltmp196, ptr %m1x, align 4
  store i32 -260, ptr %m2y, align 4
  %loadtmp197 = load i32, ptr %W, align 4
  %sub.ov.res198 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp197, i32 40)
  %sub.val199 = extractvalue { i32, i1 } %sub.ov.res198, 0
  %sub.ov.flag200 = extractvalue { i32, i1 } %sub.ov.res198, 1
  br i1 %sub.ov.flag200, label %sub.ov.fail201, label %sub.ov.ok202

sub.ov.fail201:                                   ; preds = %sub.ov.ok195
  %21 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok202:                                     ; preds = %sub.ov.ok195
  %calltmp203 = call i32 @GetRandomValue(i32 0, i32 %sub.val199)
  store i32 %calltmp203, ptr %m2x, align 4
  store i32 -460, ptr %m3y, align 4
  %loadtmp204 = load i32, ptr %W, align 4
  %sub.ov.res205 = call { i32, i1 } @llvm.ssub.with.overflow.i32(i32 %loadtmp204, i32 40)
  %sub.val206 = extractvalue { i32, i1 } %sub.ov.res205, 0
  %sub.ov.flag207 = extractvalue { i32, i1 } %sub.ov.res205, 1
  br i1 %sub.ov.flag207, label %sub.ov.fail208, label %sub.ov.ok209

sub.ov.fail208:                                   ; preds = %sub.ov.ok202
  %22 = call i32 @_write(i32 2, ptr @gstr.2, i32 50)
  call void @abort() #3
  unreachable

sub.ov.ok209:                                     ; preds = %sub.ov.ok202
  %calltmp210 = call i32 @GetRandomValue(i32 0, i32 %sub.val206)
  store i32 %calltmp210, ptr %m3x, align 4
  store i32 0, ptr %score, align 4
  store i1 false, ptr %dead, align 1
  br label %if.end189

if.then228:                                       ; preds = %if.end
  %loadtmp230 = load i32, ptr %c_red, align 4
  call void @DrawText(ptr @gstr.6, i32 190, i32 270, i32 28, i32 %loadtmp230)
  br label %if.end229

if.end229:                                        ; preds = %if.then228, %if.end
  call void @EndDrawing()
  br label %while.cond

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

attributes #0 = { sspstrong "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #1 = { "probe-stack"="inline-asm" "stack-probe-size"="4096" }
attributes #2 = { nocallback nofree nosync nounwind speculatable willreturn memory(none) }
attributes #3 = { noreturn }
