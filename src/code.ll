; ModuleID = 'StobxModule'
source_filename = "StobxModule"

@intFormat = private unnamed_addr constant [4 x i8] c"%d\0A\00", align 1
@uintFormat = private unnamed_addr constant [4 x i8] c"%u\0A\00", align 1
@i64Format = private unnamed_addr constant [6 x i8] c"%lld\0A\00", align 1
@u64Format = private unnamed_addr constant [6 x i8] c"%llu\0A\00", align 1
@floatFormat = private unnamed_addr constant [4 x i8] c"%f\0A\00", align 1
@ptrFormat = private unnamed_addr constant [4 x i8] c"%p\0A\00", align 1
@stringFormat = private unnamed_addr constant [4 x i8] c"%s\0A\00", align 1
@nullString = private unnamed_addr constant [7 x i8] c"(null)\00", align 1
@trueString = private unnamed_addr constant [5 x i8] c"true\00", align 1
@falseString = private unnamed_addr constant [6 x i8] c"false\00", align 1

define i32 @identity_u32(i32 %value) {
entry:
  %value1 = alloca i32, align 4
  store i32 %value, ptr %value1, align 4
  %value2 = load i32, ptr %value1, align 4
  ret i32 %value2

after.return:                                     ; No predecessors!
  unreachable
}

define i32 @main() {
entry:
  %calltmp = call i32 @identity_u32(i32 25)
  %0 = call i32 (ptr, ...) @printf(ptr @uintFormat, i32 %calltmp)
  ret i32 0

after.return:                                     ; No predecessors!
  unreachable
}

declare i32 @printf(ptr, ...)
