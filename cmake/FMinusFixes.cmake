# cmake/FMinusFixes.cmake: changes to FMinus at its pin that this repository needs before a pin of FMinus has them.
# cmake/Deps.cmake includes it once the checkout is populated and checked.
#
# FMinus's checkout is never edited. Each source file concerned is copied into the build folder with its fixes made
# (<build>/_deps/fminus-build/src/fixed/), and FMinus's library compiles the copy in the file's place: the same include
# folders and flags, since a file of FMinus's names its headers from src/. A copy is written at configure, and only when
# its text changes, so nothing is compiled again for a configure alone.
#
# A fix names the exact text it replaces, which must be in the file once: a pin that moved it stops the configure, and
# the fix is then dropped (FMinus has it) or made again. A working tree given by FETCHCONTENT_SOURCE_DIR_FMINUS is built
# as it is, with none of these.
#
# What they are for. The plugin runs a program inside a host, so whatever the program does must end in a sound or in a
# stop with words. What C leaves undefined LLVM takes for impossible, and it drops the code that would do it: the call
# then runs on into the machine code after it, and takes the host with it.
#   ir/Statements.cpp   with the loop budget, no loop is assumed to end (llvm.loop.mustprogress): a loop the optimiser
#                       can prove endless stays one, for the budget to stop
#   ir/Expressions.cpp  with the loop budget, an int that overflows wraps: a loop that steps past its end (`i != 0`, by
#                       twos from an odd number) is counted as it runs, a check of an index is not dropped because the
#                       sum "cannot" be negative, and a noise generator's `seed * 1664525 + 1013904223` goes below 0;
#                       and an int's / and % are defined for every operand, with what arm64's own instructions give:
#                       x / 0 is 0 and x % 0 is x, the least int / -1 itself and % -1 0 (x86-64's trap)
#   ir/Types.cpp        a float or a double made an int is the nearest int when it is out of an int's range, and 0 for a
#                       NaN, as arm64's instruction has it, on every machine and in the frozen copy, whose dials the
#                       optimiser folds (elsewhere than on arm64 by selects, which a loop's vectors take)
#   ir/Effects.cpp      the check of a nonblocking call looks into each function once, not once a path to it
include_guard(GLOBAL)

# fp_fminus_fix(<file> <what> <old> <new>): in the copy of FMinus's src/<file>, <new> in place of <old>.
function(fp_fminus_fix file what old new)
  get_property(_text GLOBAL PROPERTY "FP_FMINUS_FIXED_${file}")
  if(NOT _text)
    if(NOT EXISTS "${_fp_fminus_dir}/src/${file}")
      message(FATAL_ERROR "${PROJECT_NAME}: FMinus at ${_fp_fminus_dir} has no src/${file}, which cmake/FMinusFixes.cmake "
                          "changes (${what}): drop the fix when FMinus has it, or make it again")
    endif()
    file(READ "${_fp_fminus_dir}/src/${file}" _text)
    string(REPLACE "\r\n" "\n" _text "${_text}")            # a checkout with Windows' line ends
    set_property(GLOBAL APPEND PROPERTY FP_FMINUS_FIXED "${file}")
  endif()
  string(FIND "${_text}" "${old}" _first)
  string(FIND "${_text}" "${old}" _last REVERSE)
  if(_first EQUAL -1 OR NOT _first EQUAL _last)
    message(FATAL_ERROR "${PROJECT_NAME}: FMinus's src/${file} at ${_fp_fminus_dir} does not hold, once, the text "
                        "cmake/FMinusFixes.cmake replaces (${what}). The pin moved: drop the fix when FMinus has it, or "
                        "make it again. The text:\n${old}")
  endif()
  string(REPLACE "${old}" "${new}" _text "${_text}")
  set_property(GLOBAL PROPERTY "FP_FMINUS_FIXED_${file}" "${_text}")
endfunction()

# fp_fminus_fixed(): the copies written, and given to FMinus's library in place of their files.
function(fp_fminus_fixed)
  get_property(_files GLOBAL PROPERTY FP_FMINUS_FIXED)
  get_target_property(_sources fminus_lib SOURCES)
  get_target_property(_from fminus_lib SOURCE_DIR)
  get_target_property(_binary fminus_lib BINARY_DIR)
  foreach(_file IN LISTS _files)
    get_property(_text GLOBAL PROPERTY "FP_FMINUS_FIXED_${_file}")
    set(_copy "${_binary}/fixed/${_file}")
    set(_was "")
    if(EXISTS "${_copy}")
      file(READ "${_copy}" _was)
    endif()
    if(NOT "${_was}" STREQUAL "${_text}")
      file(WRITE "${_copy}" "${_text}")
    endif()
    list(FIND _sources "${_from}/${_file}" _at)
    if(_at EQUAL -1)
      message(FATAL_ERROR "${PROJECT_NAME}: FMinus's library at ${_fp_fminus_dir} does not compile src/${_file}, which "
                          "cmake/FMinusFixes.cmake changes: the pin moved")
    endif()
    list(REMOVE_AT _sources ${_at})
    list(INSERT _sources ${_at} "${_copy}")
  endforeach()
  set_target_properties(fminus_lib PROPERTIES SOURCES "${_sources}")
  list(JOIN _files ", " _names)
  message(STATUS "${PROJECT_NAME}: FMinus compiled with the fixes of cmake/FMinusFixes.cmake: ${_names}")
endfunction()

if(FETCHCONTENT_SOURCE_DIR_FMINUS)
  message(STATUS "${PROJECT_NAME}: FMinus's working tree is built as it is, without the fixes of cmake/FMinusFixes.cmake")
  return()
endif()

# ---- a loop that never ends ------------------------------------------------------------------------------------------
fp_fminus_fix(ir/Statements.cpp "no loop is assumed to end under the loop budget: its headers" [==[
#include "ir/Lowering.h"

#include <llvm/IR/Constants.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Metadata.h>
]==] [==[
#include "ir/Lowering.h"
#include "opt/LoopBudget.h"

#include <llvm/IR/Constants.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Metadata.h>
#include <llvm/IR/Module.h>
]==])
fp_fminus_fix(ir/Statements.cpp "no loop is assumed to end under the loop budget" [==[
    void mustProgress(llvm::BasicBlock* header, const llvm::Instruction* entry)
    {
]==] [==[
    //
    // Compiled with the loop budget (opt/LoopBudget.h), no loop says so. A loop that never ends is what the budget is
    // there to stop, and the pass that counts runs once the optimiser is done: by then a loop it had proved endless,
    // `while (k < 8) sum += x;` with its ++k forgotten, would be gone, an `unreachable` in its place, and a call would
    // run on into whatever code follows the function.
    void mustProgress(llvm::BasicBlock* header, const llvm::Instruction* entry)
    {
        if (header->getModule()->getModuleFlag(opt::kLoopBudgetFlag) != nullptr)
            return;
]==])

# ---- an int's + - * / and % ------------------------------------------------------------------------------------------
fp_fminus_fix(ir/Expressions.cpp "an int wraps under the loop budget: its headers" [==[
#include "ir/Lowering.h"

#include <llvm/ADT/APFloat.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/GlobalVariable.h>
]==] [==[
#include "ir/Lowering.h"
#include "opt/LoopBudget.h"

#include <llvm/ADT/APFloat.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/GlobalVariable.h>
#include <llvm/IR/Module.h>
]==])
fp_fminus_fix(ir/Expressions.cpp "an int wraps under the loop budget: 0 - x" [==[
                            return Value{builder_.CreateNSWNeg(value), type};   // 0 - x, as clang's
]==] [==[
                            return Value{builder_.CreateNeg(value, "", !wraps(module_)), type};   // 0 - x, as clang's
]==])
fp_fminus_fix(ir/Expressions.cpp "an int wraps under the loop budget: when it does" [==[
namespace fminus::ir::detail
{
    // `expr` lowered, failed when it or a part of it reported an error (Value: what takes it then says nothing more).
]==] [==[
namespace fminus::ir::detail
{
    namespace
    {
        // Whether an int that overflows wraps, as two's complement does on every machine: in a program compiled with
        // the loop budget (opt/LoopBudget.h). Its counts are ScalarEvolution's, which under nsw takes a loop that steps
        // past its end, `for (int i = 7; i != 0; i -= 2)`, to end about where it passes it, and the budget would charge
        // it that once, however long it ran. Without the budget an overflow is undefined, as C's is.
        bool wraps(const llvm::Module& module)
        {
            return module.getModuleFlag(opt::kLoopBudgetFlag) != nullptr;
        }
    } // namespace

    // `expr` lowered, failed when it or a part of it reported an error (Value: what takes it then says nothing more).
]==])
fp_fminus_fix(ir/Expressions.cpp "an int's / and % defined for every operand: what they give" [==[
    // The operator's instruction in `type`. For int, C's: + - * carry nsw, as clang's do, since signed overflow is
    // undefined (it is what lets LLVM widen a loop counter to 64 bits); / and % truncate toward zero, and dividing by
    // 0 is undefined; the comparisons are signed. & | ^ are and, or and xor. A shift is defined for every operand, as
]==] [==[
    namespace
    {
        // lhs / rhs, or lhs % rhs, on ints, toward zero as C has them, and defined where C leaves them undefined, with
        // what arm64's instructions give: x / 0 is 0 and x % 0 is x, and the least int divided by -1 wraps to itself,
        // with 0 left. (LLVM's sdiv and srem are undefined there, and x86-64's idiv traps, which would end the host.)
        // The division is by 1 in those two cases, so it never traps, and selects put 0 and x in their places. A
        // constant divisor but 0 and -1, the usual one, is the plain instruction.
        llvm::Value* divided(llvm::IRBuilderBase& builder, llvm::Value* lhs, llvm::Value* rhs, bool remainder)
        {
            const auto* constant = llvm::dyn_cast<llvm::ConstantInt>(rhs);
            if (constant != nullptr && !constant->isZero() && !constant->isMinusOne())
                return remainder ? builder.CreateSRem(lhs, rhs) : builder.CreateSDiv(lhs, rhs);
            llvm::Constant* zero = builder.getInt32(0);
            llvm::Constant* least =
                llvm::ConstantInt::getSigned(rhs->getType(), std::numeric_limits<std::int32_t>::min());
            llvm::Constant* minusOne = llvm::ConstantInt::getSigned(rhs->getType(), -1);
            llvm::Value* byZero = builder.CreateICmpEQ(rhs, zero, "div.zero");
            llvm::Value* past = builder.CreateAnd(builder.CreateICmpEQ(lhs, least), builder.CreateICmpEQ(rhs, minusOne),
                                                  "div.past");
            llvm::Value* by = builder.CreateSelect(builder.CreateOr(byZero, past), builder.getInt32(1), rhs, "div.by");
            if (remainder)
                return builder.CreateSelect(byZero, lhs, builder.CreateSRem(lhs, by), "rem");
            return builder.CreateSelect(byZero, zero, builder.CreateSDiv(lhs, by), "div");
        }
    } // namespace

    // The operator's instruction in `type`. For int, C's: + - * carry nsw, as clang's do, since signed overflow is
    // undefined (it is what lets LLVM widen a loop counter to 64 bits), but not under the loop budget, where an int
    // wraps (wraps(), above); / and % truncate toward zero, and are defined for every operand (divided(), above), but
    // in a constant of the top level, where dividing by 0 stays the error it is in C; the comparisons are signed.
    // & | ^ are and, or and xor. A shift is defined for every operand, as
]==])
fp_fminus_fix(ir/Expressions.cpp "an int wraps under the loop budget" [==[
            case ast::BinaryOp::Add:
                return builder_.CreateNSWAdd(lhs, rhs);
            case ast::BinaryOp::Subtract:
                return builder_.CreateNSWSub(lhs, rhs);
            case ast::BinaryOp::Multiply:
                return builder_.CreateNSWMul(lhs, rhs);
]==] [==[
            case ast::BinaryOp::Add:
                return builder_.CreateAdd(lhs, rhs, "", false, !wraps(module_));
            case ast::BinaryOp::Subtract:
                return builder_.CreateSub(lhs, rhs, "", false, !wraps(module_));
            case ast::BinaryOp::Multiply:
                return builder_.CreateMul(lhs, rhs, "", false, !wraps(module_));
]==])
fp_fminus_fix(ir/Expressions.cpp "an int's / and % defined for every operand" [==[
            case ast::BinaryOp::Divide:
                return builder_.CreateSDiv(lhs, rhs);
            case ast::BinaryOp::Remainder:
                return builder_.CreateSRem(lhs, rhs);
]==] [==[
            case ast::BinaryOp::Divide:
                return atTopLevel() ? builder_.CreateSDiv(lhs, rhs) : divided(builder_, lhs, rhs, false);
            case ast::BinaryOp::Remainder:
                return atTopLevel() ? builder_.CreateSRem(lhs, rhs) : divided(builder_, lhs, rhs, true);
]==])

# ---- a float or a double made an int ---------------------------------------------------------------------------------
fp_fminus_fix(ir/Types.cpp "a float made an int defined for every value: its headers" [==[
#include <llvm/IR/Constants.h>

#include <cstdint>
]==] [==[
#include <llvm/ADT/APFloat.h>
#include <llvm/ADT/APSInt.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Intrinsics.h>
#include <llvm/TargetParser/Host.h>
#include <llvm/TargetParser/Triple.h>

#include <cstdint>
#include <limits>
]==])
fp_fminus_fix(ir/Types.cpp "a float made an int defined for every value: what it gives" [==[
    // C's implicit conversions, and OpenCL C's for vectors. Between scalars: a bool is 0 or 1 as an int, a float or a
    // double; an int is exact as a float up to 2^24 and rounded beyond, and exact as a double; a float is exact as a
    // double, and a double rounds to the nearest float (to infinity past the greatest); a float or a double becomes an
    // int truncated toward zero (out of int's range the result is undefined, as in C); and a number is `x != 0` as a
]==] [==[
    namespace
    {
        // `value`, a float or a double, as an int: truncated toward zero, and the nearest int when that is out of an
        // int's range, 0 for a NaN, which is what arm64's fcvtzs gives. C leaves those undefined, and LLVM's fptosi is
        // poison there: where one folds (a frozen parameter at 0 in `(int)(1000.0f / hz[0])`), a branch on it is
        // undefined too, and the optimiser deletes it with all that follows, so a call would run on past the
        // function's end.
        // On arm64 it is llvm.fptosi.sat, that one instruction. On another target selects take the fptosi where it is
        // defined and the answer above where it is not: the optimiser drops the ones a value cannot need (after
        // `fmaxf(x, 1)` it is no NaN, nor under the least int) and vectorises the rest. x86-64 has no instruction for
        // llvm.fptosi.sat, and LLVM takes a vector of them there a lane at a time: a loop, five to six times as long.
        llvm::Value* truncated(llvm::IRBuilderBase& builder, llvm::Value* value, bool arm64)
        {
            if (const auto* constant = llvm::dyn_cast<llvm::ConstantFP>(value))
            {
                llvm::APSInt integer(32, false);   // convertToInteger's saturates too
                bool exact = false;
                constant->getValueAPF().convertToInteger(integer, llvm::APFloat::rmTowardZero, &exact);
                return builder.getInt(integer);
            }
            llvm::Type* types[] = {builder.getInt32Ty(), value->getType()};
            if (arm64)
                return builder.CreateIntrinsic(llvm::Intrinsic::fptosi_sat, types, {value}, {}, "conv");
            using Int = std::numeric_limits<std::int32_t>;
            llvm::Constant* past = llvm::ConstantFP::get(value->getType(), 2147483648.0);   // 2^31, exact as either
            llvm::Constant* least = llvm::ConstantFP::get(value->getType(), -2147483648.0);
            llvm::Value* result =
                builder.CreateSelect(builder.CreateFCmpULT(value, past), builder.CreateFPToSI(value, types[0]),
                                     builder.getInt32(Int::max()));
            result = builder.CreateSelect(builder.CreateFCmpOGE(value, least), result,
                                          llvm::ConstantInt::getSigned(types[0], Int::min()));
            return builder.CreateSelect(builder.CreateFCmpORD(value, value), result, builder.getInt32(0), "conv");
        }
    } // namespace

    // C's implicit conversions, and OpenCL C's for vectors. Between scalars: a bool is 0 or 1 as an int, a float or a
    // double; an int is exact as a float up to 2^24 and rounded beyond, and exact as a double; a float is exact as a
    // double, and a double rounds to the nearest float (to infinity past the greatest); a float or a double becomes an
    // int truncated toward zero, the nearest int when it is out of int's range and 0 for a NaN (truncated(), above; in
    // a constant of the top level that is no constant, as in C); and a number is `x != 0` as a
]==])
fp_fminus_fix(ir/Types.cpp "a float made an int defined for every value" [==[
            if (type == ast::Type::Int)
                return fromFloating ? builder_.CreateFPToSI(value.ir, typeOf(type), "conv")
                                    : builder_.CreateZExt(value.ir, typeOf(type), "conv");
]==] [==[
            if (type == ast::Type::Int && fromFloating)
            {
                if (atTopLevel())
                    return builder_.CreateFPToSI(value.ir, typeOf(type), "conv");
                const llvm::Triple triple(targetTriple_.empty() ? llvm::sys::getProcessTriple() : targetTriple_);
                return truncated(builder_, value.ir, triple.isAArch64());
            }
            if (type == ast::Type::Int)
                return builder_.CreateZExt(value.ir, typeOf(type), "conv");
]==])

# ---- the check of a nonblocking call ---------------------------------------------------------------------------------
fp_fminus_fix(ir/Effects.cpp "each function looked into once: its headers" [==[
#include "ir/Lowering.h"

namespace fminus::ir::detail
]==] [==[
#include "ir/Lowering.h"

#include <algorithm>

namespace fminus::ir::detail
]==])
fp_fminus_fix(ir/Effects.cpp "each function looked into once: what a look keeps" [==[
    // Why a call of `callee` breaks `required`: the notes that explain it (none for an allocation builtin, which needs
    // no explaining), or nothing when the call is fine. A function already being looked into (recursion) adds nothing
    // the first look will not find.
]==] [==[
    // Why a call of `callee` breaks `required`: the notes that explain it (none for an allocation builtin, which needs
    // no explaining), or nothing when the call is fine. `looking` holds the functions looked into so far, in order of
    // their names, and one of them adds nothing: it is being looked into (recursion), or it was, and nothing was wrong
    // with it, since a look ends at the first call that is not fine. So a look goes into each function once, however
    // many calls reach it.
]==])
fp_fminus_fix(ir/Effects.cpp "each function looked into once" [==[
        if (std::ranges::find(looking, callee) != looking.end())
            return std::nullopt;
        looking.push_back(callee);
]==] [==[
        const auto place = std::ranges::lower_bound(looking, callee);
        if (place != looking.end() && *place == callee)
            return std::nullopt;
        looking.insert(place, callee);
]==])
fp_fminus_fix(ir/Effects.cpp "each function looked into once: none forgotten" [==[
                notes->insert(notes->end(), inner->begin(), inner->end());
                break;
            }
        }
        looking.pop_back();
        return notes;
]==] [==[
                notes->insert(notes->end(), inner->begin(), inner->end());
                break;
            }
        }
        return notes;
]==])

fp_fminus_fixed()
