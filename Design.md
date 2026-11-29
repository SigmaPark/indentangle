# Indentangle 설계 (v1)

> 상태: v1(2026-12-01). v0 초안에 소유자 결정(2026-12-01) 열 가지와 기획안(`Plan.md`)의 수정안 R1~R10 을 반영했다. M1~M3 의 구현은 이 문서를 따른다.
> 표시 — **[결정]** 은 소유자가 정한 것, **[확인]** 은 실제 파일을 읽어 확인한 것, **[추정]** 은 확인하지 못한 것, **[구현]** 은 결정을 구현하며 이 문서가 정한 세부다.

## Indentangle 이 무엇인가

Indentangle 은 C++/CUDA 소스의 **들여쓰기가 얽힌 정도**를 재는 채점기(퀄리파이어)다.
린터가 흠을 찾아 지적한다면, 퀄리파이어는 더 나은 쪽에 높은 점수를 주어 방향을 준다.
줄마다 들여쓰기 깊이를 세워 히스토그램을 만들고, 그 왼쪽 여백에 들어가는 직사각형(깊이 k × 지속 줄 수 L)의 넓이로 채점한다.
깊은 곳에 오래 머무는 코드일수록 빚이 크고, 짧은 스코프로 끊은 코드일수록 빚이 작다.
입력은 'Sigma 코드 서식 규약'(SSCF, 검사기 이름 `sak`)을 지킨 코드라고 전제한다. 그 규약이 들여쓰기를 고정해 주므로 측정이 뜻을 가진다.

채점식(명세 초안 v0, 2026-11-19)과 v1 의 정의는 이렇다.

- **코드 줄:** 투명한 줄이 아닌 줄. 투명한 줄은 빈 줄, 주석만 있는 줄, 전처리 줄, 리터럴·블록 주석 안에서 시작해 코드가 없는 줄, 접근 지정자만 있는 줄이다(§3). **[결정 1·2]**
- **블록:** 어떤 k ≥ 1 에 대해, 깊이가 k 이상인 **코드 줄**이 (투명한 줄을 건너뛰어) 끊김 없이 이어진 극대 구간. 길이 L 은 그 안의 **코드 줄 수**, 넓이 a = k · L. **[결정 1]**
- **블록 점수:** s(a) = 100 × (1 − (a / a₀)ᵖ). **a₀ = 600, p = 2.** 상한 100, 하한 없음.
- **빚:** debt(b) = L × (100 − s(a)) = 100 · L · (a / a₀)ᵖ. 파일의 빚 Debt = Σ debt(b). 판정은 빚으로 한다. p = 2 에서 빚은 L 의 세제곱으로 자라며, 이것은 의도된 것이다. **[결정 4]**
- **총점:** Score = 100 − Debt / A, A = Σ L = (모든 코드 줄의 깊이 합). 칸 가중 평균 Σ L · s(a) / A 와 같은 값이며, 사람이 보는 요약으로 남긴다. **[결정 4]**

## 0. 결론

**`lib/` 에 «줄 → 줄 정보(종류·깊이) → 블록 → 점수·빚 → 기준선 비교» 를 순수 함수로 두고, `app/` 은 sak 과 같은 문법으로 인자를 읽어 quickfix 줄 또는 JSON 으로 찍기만 한다.**

- **명령줄:** sak 의 문법을 따르되 대상을 여럿 받는다. 측정에 성공하면 종료 코드 0, 인자 오류·대상 없음·읽지 못한 파일은 2, 1 은 `--gate` 몫으로 비워 둔다. **[결정 7]**
- **줄 분류:** 한 번의 분류가 줄마다 `{kind, depth}` 를 낸다. 투명한 줄은 블록을 잇되 L 과 A 에 들지 않는다. 지워도 넣어도 값이 같다. **[결정 1·2]**
- **이름공간 합산:** 같은 이름공간 경로(또는 `extern "C"`)가 직접 연 블록들을 한 블록으로 합쳐 잰다. **[결정 3]**
- **판정은 빚:** 블록 줄에는 나누지 않은 `debt` 를, 파일·합계 줄에는 `score` 와 `debt` 를 찍는다. **[결정 4]**
- **기준선 비교:** `--against <폴더>` 가 같은 상대 경로의 옛 파일을 직접 재어 견준다. 블록은 (깊이, 공백을 정규화한 코드 줄 내용의 해시)로 가린다. `--json` 이 같은 내용을 기계용으로 낸다. **[결정 6]**
- **에이전트 할 일에서 빼는 것:** 이름공간·`extern "C"` 블록은 손댄 블록 목록과 게이트 판정에서 빠진다. 빚은 파일 합계에 그대로 든다. **[결정 10]**
- **래퍼(git·sak·indentangle 을 묶는 것)는 이 저장소 밖에 둔다.** Indentangle 은 git 도 sak 도 모른다. **[결정 9]**

## 1. 명령줄 명세

### 1.1 sak 에서 확인한 사실 [확인: `Sigma_Style_Code_Formatting/app/main.cpp`, main @ 12b82e4]

- 사용법은 넷이다.

		sak <file>
		sak <directory> [-r]
		sak <file> -b <start>:<end>    (e.g. 3:50, 3:, :50)
		sak edit <file|directory> [-r] [-b <start>:<end>] [-n|--dry-run]

- **줄 범위는 `파일:범위` 가 아니라 `-b` 옵션이다.** `a:b`, `a:`, `:b` 를 받고, 1 기준 닫힌 구간이며, 숫자가 아니거나 0 이거나 시작 > 끝이면 거부한다.
- **대상은 하나만 받는다.** 둘째 대상이 오면 `error: unexpected argument: …` 로 끝낸다.
- **대상 확장자**는 `.cpp .hpp .cu .cuh .h` 이고 대소문자를 가리지 않는다. 폴더는 `-r` 이 없으면 바로 아래만, 있으면 하위까지 모으고, 경로를 사전식으로 정렬한다.
- **조합 제약:** `-b` 와 `-r` 은 함께 쓸 수 없다. `-r` 은 폴더에만, `-b` 는 파일에만 쓴다.
- **범위의 뜻:** 파일 전체를 분석한 뒤 범위 밖의 위반을 출력에서 거른다.
- **출력:** 위반은 stdout 에 `경로:줄:열 [규칙] 문구`, 폴더일 때 끝에 `[sak] N file(s), M violation(s)`. 오류와 사용법은 stderr.
- **종료 코드:** 0 위반 없음, 1 위반 있음, 2 인자 오류·대상 없음.

### 1.2 Indentangle 의 문법 [결정 7]

	indentangle <file|directory>... [-r] [--top <N|all>] [--a0 <x>] [--p <x>]
	indentangle <file> -b <start>:<end>    (e.g. 3:50, 3:, :50)
	indentangle <file|directory>... --against <baseline-dir> [--json] [--gate]

| 옵션 | 뜻 | 기본값 |
|---|---|---|
| `-r` | 폴더 대상을 하위까지 모은다 | 꺼짐 |
| `-b <시작>:<끝>` | 그 줄 범위의 칸만 투표시킨다(§1.5). 대상이 파일 하나일 때만 | 파일 전체 |
| `--top <N>` | 빚 순 블록 목록을 위에서 N 개만 찍는다. `--top all` 은 전부, `--top 0` 은 요약 줄만 | 10 |
| `--a0 <수>` | 영점 넓이 a₀ (양수) | 600 |
| `--p <수>` | 지수 p (양수) | 2 |
| `--against <폴더>` | 대상과 같은 상대 경로의 옛 파일을 그 폴더에서 찾아 견준다(§6.3) | 꺼짐 |
| `--json` | quickfix 줄 대신 JSON 하나를 stdout 에 낸다(§1.7) | 꺼짐 |
| `--gate` | 막는 단계의 자리. 지금은 받아들이기만 하고 판정하지 않는다(stderr 에 알림). `--against` 가 필요하다 | 꺼짐 |

sak 과 다르게 하는 곳과 이유는 이렇다.

| 다른 점 | 이유 |
|---|---|
| 대상을 여럿 받는다(파일과 폴더를 섞어도 된다) | 래퍼가 «이번에 손댄 파일들»을 한 번에 넘긴다 |
| 측정에 성공하면 종료 코드 0 | 퀄리파이어는 위반을 세지 않는다. 보고 먼저, 막는 것은 나중(2026-11-30 결정) |
| 읽지 못한 파일이 있으면 나머지를 재고 종료 코드 2 | 빠진 파일이 있으면 합계가 틀린 값이 된다 |
| 모르는 `-` 옵션은 오류(`error: unknown option: …`) | 옵션이 늘어 오타가 대상으로 읽히면 `no such file` 로 엉뚱하게 끝난다 |
| `edit` 모드 없음 | 고칠 것을 알려 줄 뿐, 고치는 것은 사람이나 에이전트의 일이다 |

대상 확장자, `-r`·`-b` 의 조합 제약, 범위 문법, 오류 문구의 꼴은 sak 과 같다. 다음은 Indentangle 이 더한 제약이다. [구현]

- `-b` 는 대상이 정확히 파일 하나일 때만 받는다(`error: -b requires exactly one file`). `--against` 와 함께 쓸 수 없다.
- `-r` 은 대상 가운데 폴더가 하나도 없으면 `error: -r requires a directory`.
- `--against` 의 폴더가 없으면 `error: --against requires a directory: …`.
- 값을 받는 옵션에 값이 없으면 `error: --top requires a value` 꼴, 값이 틀리면 `error: invalid --top value: …` 꼴.

### 1.3 종료 코드 [결정 7]

| 코드 | 뜻 |
|---|---|
| 0 | 측정 성공(점수와 무관) |
| 1 | `--gate` 에 걸림 — 막는 단계(M5)의 자리. 지금은 내지 않는다 |
| 2 | 인자 오류, 대상 없음, 읽지 못한 파일 |

### 1.4 출력 — quickfix 줄 [구현]

한 줄이 한 측정이고, 블록 줄은 `경로:줄:열:` 로 시작해 vim quickfix 가 그대로 읽는다. `sak` 의 줄과 이어 붙여도 그대로 quickfix 다.

	app/check_line.cpp:120:1: [indentangle] 3x84 a=252 s=82.36 debt=1481.76
	app/check_line.cpp:40:1: [indentangle] 1x310(3) a=310 s=73.31 debt=8275.28
	[indentangle] app/check_line.cpp score 71.25 debt 52730.00 cells 1834 blocks 212 lines 1620 functions 31 macro 12
	[indentangle] 13 file(s), score 68.90 debt 91200.00 cells 20417, a0=600 p=2

- **블록 줄:** `k x L`, 넓이, 점수, 빚. 빚이 큰 순서이고, 같으면 경로·줄 순서다. 줄 번호는 블록의 첫 코드 줄이다. 여러 파일이면 모든 파일의 블록을 한 목록에서 견준다.
- **합친 블록:** 이름공간 합산(§4)으로 여러 구간이 한 블록이 되면 `1x310(3)` 처럼 구간 수를 괄호로 붙이고, 줄 번호는 첫 구간의 첫 줄이다.
- **파일 줄:** 파일마다 한 줄. `score`·`debt`·`cells`(A)·`blocks`(블록 수)·`lines`(코드 줄 수)·`functions`(함수 정의 수, §2.4)·`macro`(매크로 줄 수, §3.5).
- **합계 줄:** 대상의 수와 무관하게 늘 찍는다. 끝에 그 실행에 쓴 `a0`·`p` 를 싣는다 — 래퍼가 기본값이 아닌 실행을 가려낼 수 있어야 한다(기획안 G12). v0 는 대상이 여럿일 때만 찍었으나, 매개변수를 늘 싣기 위해 바꿨다.
- **수치:** 점수와 빚은 소수 둘째 자리 고정, 넓이와 칸 수는 정수, `a0`·`p` 는 가장 짧은 십진 표기(`600`, `2`, `2.5`).
- 결과는 stdout, 오류와 사용법은 stderr 로 낸다.

`--against` 를 주면 상태 낱말과 기준선 값이 붙는다(§6.3).

	app/check_line.cpp:40:1: [indentangle] shrunk 1x210 a=210 s=87.75 debt=2572.50 was 1x310 a=310 debt=8275.28
	app/check_line.cpp:120:1: [indentangle] grown 3x84 a=252 s=82.36 debt=1481.76 was 3x60 a=180 debt=540.00
	app/check_line.cpp:310:1: [indentangle] new 2x40 a=80 s=98.22 debt=71.11
	[indentangle] app/check_line.cpp score 71.25 -> 74.10 debt 52730.00 -> 47490.00 cells 1834 -> 1790 blocks 212 -> 214 lines 1620 -> 1601 functions 31 -> 33 macro 12 -> 12
	[indentangle] 3 file(s), score 68.90 -> 70.10 debt 91200.00 -> 85960.00 cells 20417 -> 20380, touched 3 block(s): 1 grown, 1 shrunk, 1 new, 0 same, a0=600 p=2

- 상태 낱말은 `grown`·`shrunk`·`new`·`same`(손댔으나 넓이가 같다) 넷이다.
- 블록 목록은 **손댄 블록만**, 빚이 큰 순서로 찍는다. `--top` 도 손댄 블록에만 건다. 손대지 않은 블록의 빚은 파일 줄의 합계에만 든다.
- 좋아진 것도 찍는다. 퀄리파이어는 당근이다.
- 기준선 폴더에 그 파일이 없으면(새 파일) 기준선을 빈 파일로 보고, 모든 블록이 `new` 다.

### 1.5 줄 범위(`-b`)를 준 경우 [결정 7]

sak 과 같은 원칙이다 — **파일 전체로 줄 정보와 블록을 세운 뒤, 범위 안의 칸만 투표시킨다.**

	cells_R(b) = |b ∩ R|  (범위 안에 든 b 의 코드 줄 수)
	debt_R(b)  = cells_R(b) × (100 − s(a_b))
	Score(R)   = 100 − Σ debt_R / Σ cells_R

- 블록의 넓이 a_b 는 범위와 무관하게 **블록 전체**로 잰다. 범위 경계에 걸린 블록도 잘리지 않는다.
- 범위 안에 칸이 없는 블록은 목록에 찍지 않는다. 블록 줄 끝에 `cells=N` 을 붙인다.
- 코드 줄 수·함수 수·매크로 줄 수는 파일 전체의 값이다.
- 범위가 파일 전체면 범위가 없을 때와 같은 값이다.

| 견준 안 | 버린 이유 |
|---|---|
| 범위 안 줄만으로 블록을 세운다 | 긴 블록의 한가운데를 범위로 잡으면 블록이 짧아 보인다. 범위를 좁히는 것만으로 점수가 오른다 |
| 범위에 온전히 든 블록만 센다 | 범위를 감싼 바깥 블록(함수 몸통, 이름공간)이 빠져, 가장 큰 빚이 보이지 않는다 |

### 1.6 대상과 기준선의 짝 [결정 6·9]

- 대상 파일의 경로는 명령줄에 준 그대로(폴더는 그 아래를 모은 경로) 찍는다. 래퍼와의 계약은 현재 폴더 기준 상대 경로다.
- `--against D` 를 주면 대상 경로 P 의 기준선은 `D/P` 다. 없으면 새 파일이다(§1.4).
- 기준선에만 있고 대상에 없는 파일(지운 파일)은 보지 않는다. 래퍼의 일이다.

### 1.7 `--json` [결정 6, 구현]

같은 내용을 기계가 읽는 꼴로 stdout 에 낸다. 쓰기만 하므로 의존이 없다. 블록 목록의 선택(손댄 블록만, `--top`)은 quickfix 와 같고, 파일 안에서 빚 순서로 담는다.

| 자리 | 필드 |
|---|---|
| 맨 위 | `tool`, `version`, `params{a0, p}`, `against`(경로 또는 null), `range`([시작, 끝] 또는 null), `files[]`, `total`, `gate` |
| `files[]` | `path`, `code_lines`, `cells`, `blocks_count`, `score`, `debt`, `functions`, `macro_lines`, `base{…같은 필드}`(없으면 null), `blocks[]`, `removed[]` |
| `blocks[]` | `line`, `depth`, `length`, `cells`, `spans[[첫 줄, 끝 줄]]`, `area`, `score`, `debt`, `state`(없으면 null), `header`(머리 줄 번호 또는 null), `scope`(이름공간·`extern "C"` 블록이면 true), `hash`(16자리 16진), `base{line, depth, length, area, debt}`(없으면 null) |
| `removed[]` | 기준선에 있었으나 지금 짝 없이 사라진 블록 `{line, depth, length, area, debt}`. 파일 빚의 차이를 재구성하는 데 쓴다(§6.3) |
| `total` | `files`, `cells`, `score`, `debt`, `base{cells, score, debt}`, `touched{count, grown, shrunk, new, same}` (`--against` 가 없으면 `base`·`touched` 가 null) |
| `gate` | `enabled`(지금은 늘 false), `floor`(150), `failed[]`(비어 있음) |

줄 번호는 모두 1 기준이다. 수치는 quickfix 와 같은 자릿수로 낸다.

## 2. 라이브러리 설계

### 2.1 언어와 구성 [결정 8]

- **C++17.** 외부 의존은 테스트의 How2use 뿐이다.
- **`include/indentangle/`** 에 공개 헤더, **`lib/`** 에 구현, **`app/`** 에 인자 해석·파일 모으기·출력, **`test/`** 에 How2use 기반 시험과 고정 파일.
- 파일을 읽는 일과 경로를 모으는 일은 `app/` 에 둔다. 라이브러리는 줄 목록을 받아 값을 돌려주는 순수 함수만 가진다.
- 이름공간 `idt`. 이름 짓기는 sak 의 결(자유 함수는 대문자로 시작, `is_` 는 소문자)을 따른다.

### 2.2 공개 API [구현]

```C++
namespace idt{
	using Lines = std::vector<std::string>;

	enum class Line_kind{ code, blank, comment, preproc, macro, literal_body, access_label };

	struct Line_info{
		Line_kind kind;
		std::size_t depth;
		std::string code;
	};

	struct Line_span{
		std::size_t first;
		std::size_t last;
	};

	struct Block{
		std::size_t depth;
		std::size_t length;
		std::vector<Line_span> spans;
		std::size_t header;
		std::uint64_t hash;
		std::uint64_t anchor;
		std::string scope;
	};

	struct Params{
		double a0;
		double p;
	};

	struct Census{
		std::size_t code_lines;
		std::size_t macro_lines;
		std::size_t functions;
	};

	struct Scored_block{
		Block block;
		std::size_t cells;
		std::size_t area;
		double score;
		double debt;
	};

	struct Report{
		std::vector<Scored_block> blocks;
		std::size_t cells;
		double score;
		double debt;
		Census census;
	};

	enum class Change{ grown, shrunk, added, same };

	struct Touched{
		std::size_t now;
		Change change;
		std::optional<std::size_t> base;
	};

	struct Delta{
		std::vector<Touched> touched;
		std::vector<std::size_t> removed;
	};

	auto is_transparent(Line_kind const kind)->bool;
	auto Profile(Lines const &lines)->std::vector<Line_info>;
	auto Blocks(std::vector<Line_info> const &infos)->std::vector<Block>;
	auto Aggregate(std::vector<Block> blocks)->std::vector<Block>;
	auto Take_census(std::vector<Line_info> const &infos)->Census;
	auto Count_functions(std::vector<Line_info> const &infos)->std::size_t;
	auto Default_params()->Params;
	auto Block_score(double const area, Params const &params)->double;

	auto Evaluate(
		std::vector<Line_info> const &infos, std::vector<Block> const &blocks,
		Line_span const range, Params const &params
	)->Report;

	auto Measure(Lines const &lines, Line_span const range, Params const &params)->Report;
	auto Compare(Report const &base, Report const &now)->Delta;
}
```

| 헤더 | 담는 것 |
|---|---|
| `include/indentangle/profile.hpp` | `Lines`, `Line_kind`, `Line_info`, `is_transparent`, `Profile` |
| `include/indentangle/block.hpp` | `Line_span`, `Block`, `Blocks`, `Aggregate` |
| `include/indentangle/census.hpp` | `Census`, `Take_census`, `Count_functions` |
| `include/indentangle/score.hpp` | `Params`, `Scored_block`, `Report`, `Default_params`, `Block_score`, `Evaluate`, `Measure` |
| `include/indentangle/compare.hpp` | `Change`, `Touched`, `Delta`, `Compare` |

- **`Line_info::code`** 는 그 줄의 코드를 정규화한 글이다(투명한 줄은 빈 글). 주석을 지우고, 리터럴 밖의 공백은 식별자 글자 둘 사이에서만 한 칸으로 남기고 모두 지운다. 리터럴 안의 글은 그대로 둔다. 블록 해시, 머리 줄 판정(이름공간), 함수 세기가 모두 이 글을 쓴다 — 분류를 두 번 하지 않는다(기획안 R4). v0 의 `Classify` + `Depth_profile` 은 `Profile` 하나가 됐다.
- **`Block::length`** 는 코드 줄 수, `spans` 는 첫·끝 코드 줄(0 기준)이다. 합친 블록이면 구간이 여럿이다.
- **`Block::header`** 는 블록 첫 코드 줄 바로 앞의 코드 줄(머리 줄, 0 기준). 없으면 `npos`.
- **`Block::hash`** 는 (깊이, 블록 안 코드 줄들의 `code`) 의 해시, **`Block::anchor`** 는 (깊이, 바깥 블록들의 머리 줄 글, 자기 머리 줄 글)의 해시다. 둘 다 FNV-1a 64비트라 플랫폼과 무관하게 같다(§6.3).
- **`Block::scope`** 는 이름공간·`extern "C"` 가 직접 연 블록일 때 그 경로(예: `n:idt/n:`), 아니면 빈 글이다(§4).
- `Params` 에 기본 멤버 초기화값을 두지 않고 `Default_params()` 가 600 과 2 를 돌려준다.
- v0 의 `Deficit` 는 없앴다. 빚은 분모가 필요 없어 `Scored_block::debt` 로 저장한다.
- `Measure` 는 `Profile → Blocks → Aggregate → Evaluate` 를 잇는 편의 함수다.

### 2.3 구현 때 지킬 결

- 서식은 SSCF 를 따르고, sak main 으로 `sak -r app`·`-r lib`·`-r include`·`-r test` 가 0 이 될 때까지 고친다. **[결정 8]**
- 취권의 결(불변 우선, IIFE const, 좁은 스코프, 표준 알고리즘, 람다 이름 `*_f`)로 쓴다.
- 주석은 달지 않는다(라행선만 예외). 설명이 필요한 것은 이 문서와 커밋 메시지에 적는다.
- Indentangle 자신의 소스를 Indentangle 로 재어 본다(CTest 의 자기 적용 시험).

### 2.4 함수 수 [구현]

파일 줄의 `functions` 는 **몸통이 있는 함수 정의**의 수다. 코드 줄의 `code` 를 이어 토큰으로 자르고, 여는 괄호 `(` 마다 다음을 본다.

1. 짝이 되는 `)` 뒤에 한정자(`const` `volatile` `noexcept[(…)]` `throw(…)` `override` `final` `mutable` `&` `&&`), 후행 반환 `->…`, 생성자 초기화 목록 `: 멤버(…)`·`멤버{…}` 만 오고 `{` 에 닿으면 정의 후보다.
2. `(` 바로 앞이 식별자·`>`·`operator…` 이어야 한다. `if` `for` `while` `switch` `catch` 와 `if constexpr`, `sizeof` 같은 키워드면 아니다.
3. `(` 바로 앞이 `]` 이면 람다다. 람다는 세지 않는다.
4. 하나를 세면 그 몸통의 `{` 까지 건너뛴다(초기화 목록의 괄호를 다시 세지 않는다).

선언(`;`)·`= default`·`= 0`, 전처리 줄 안의 정의(매크로)는 세지 않는다. 한 줄 정의(`auto f() const->int{ return x; }`)는 센다. 매크로 호출이 `(…){` 꼴이면 함수로 센다 — 시험 틀의 매크로가 실제로 함수를 정의하므로 틀린 값이 아니다. 기획안 G13(뜻 없는 쪼개기)을 래퍼가 보도록 내는 곁 숫자이며, 판정에는 쓰지 않는다.

## 3. 줄 분류와 깊이

### 3.1 SSCF 가 이미 고정해 주는 것 [확인: `Canon.md` v3.6.0]

| 조항 | 내용 | 여기에 주는 것 |
|---|---|---|
| §1.3 | 들여쓰기는 탭이다. 행 머리의 백문자는 모두 들여쓰기다 | 깊이 = 행 머리 탭 수 |
| §8.2 | 연속한 공백 4칸은 탭 하나로 해석한다. 남는 1~3칸은 위반이다 | 깊이 단위 |
| §9.4 | 공행은 위아래 인접 행의 깊이가 같을 때만 올 수 있고, 그 깊이를 공유한다 | 빈 줄의 깊이 |
| §5.4 | 다중행 괄호의 속 줄은 한 단계 깊다 | 이어쓰기의 배경 |
| §2 | 주석·전처리 지시문·비활성 분기에는 행 길이와 탭 들여쓰기 규칙만 적용한다 | 0열에 서도 위반이 아니다 → sak 이 막아 주지 않는다 |

### 3.2 줄의 종류 [결정 1·2, 구현]

| 종류 | 무엇인가 | 투명한가 |
|---|---|---|
| `code` | 아래 어느 것도 아닌 줄 | 아니다 |
| `blank` | 백문자만 있는 줄 | 투명 |
| `comment` | 주석만 있는 줄, 블록 주석 안에서 시작해 닫힌 뒤 코드가 없는 줄, `//` 줄이 백슬래시로 이어진 줄 | 투명 |
| `preproc` | 첫 일반문자가 `#` 인 줄과 그 백슬래시 이음 줄(`#define` 제외) | 투명 |
| `macro` | `#define` 줄과 그 백슬래시 이음 줄 | 투명 |
| `literal_body` | 원시 문자열·이어진 문자열 안에서 시작해 닫힌 뒤 코드가 없는 줄 | 투명 |
| `access_label` | `public:` `protected:` `private:` 만 있는 줄(뒤의 주석은 무시) | 투명 |

- `case`·`default` 줄은 `code` 이고 쓰인 깊이대로 센다. 구간마다 실제 분기다. **[결정 2]**
- `#if 0` 따위의 비활성 분기는 가리지 않는다. 쓰인 대로 코드다.

### 3.3 깊이 [결정 1·5, 구현]

| 줄 | 깊이 |
|---|---|
| 코드 줄 | 행 머리 백문자: 탭 1 = 1, 연속 공백 4칸 = 1, 남는 공백은 버린다 |
| 리터럴·블록 주석 안에서 시작해 닫는 기호 뒤에 코드가 있는 줄 | 코드 줄이다. 깊이는 **리터럴이 열린 줄에서 본 마지막 코드 줄의 깊이**(여는 줄이 코드 줄이면 그 줄의 깊이)를 받는다. 행 머리 백문자는 들여쓰기로 읽지 않는다 (기획안 R2) |
| 투명한 줄 | 앞뒤로 가장 가까운 코드 줄 깊이 중 작은 값. 한쪽이 없으면 0 |

- 투명한 줄은 L 과 A 에 들지 않으므로, 블록을 세울 때는 **코드 줄만 차례로 본다.** 투명한 줄의 깊이는 표시용이며, «작은 값» 규칙은 코드 줄만 보는 것과 같은 블록을 낸다. 그래서 빈 줄·0열 주석·0열 `#if`·접근 지정자를 넣거나 빼도 모든 값이 같다(기획안 G1·G2·G5).
- 줄바꿈 이어쓰기와 IIFE 선언 꼴은 **쓰인 깊이대로** 센다. **[결정 5]** IIFE 선언 꼴이 빚에서 차지하는 비중은 §11 의 실측에 싣는다.
- 원시 문자열의 닫는 줄 `)";` 이 0열에 서도 블록이 끊기지 않는다(기획안 G3).

### 3.4 줄 분류기가 보는 것

- 블록 주석 `/* … */` 안인가
- 원시 문자열 `R"delim( … )delim"` 안인가(접두 `L` `u` `U` `u8` 포함)
- 백슬래시로 이어진 문자열·`//` 주석 안인가
- 앞 줄이 백슬래시로 끝난 전처리 줄인가, 그것이 `#define` 인가
- 이 줄의 첫 일반문자가 `#` 인가

한 줄 안에서는 따옴표를 따라가 문자열·문자 리터럴 속의 `/*` 와 `//` 를 건너뛴다. 숫자의 자릿수 구분자 `1'000` 은 문자 리터럴로 읽지 않는다. 토큰 종류나 괄호 짝은 보지 않는다. 줄 끝 `\r` 과 파일 머리의 UTF-8 BOM 은 버린다.

### 3.5 매크로 줄 수 [결정, 기획안 G8]

파일 줄의 `macro` 는 `macro` 종류의 줄 수, 곧 `#define` 줄과 그 이음 줄의 수다. 몸통을 여러 줄 매크로로 옮기면 전처리 줄이라 투명해지므로, 그 대신 이 수가 는다. 래퍼가 보고에 올린다.

## 4. 이름공간 합산 [결정 3·10]

### 4.1 구멍

이름공간은 뜻을 바꾸지 않고 닫았다 다시 열 수 있다. 600줄을 감싼 이름공간(1 × 600, 0점)을 가운데서 한 번 닫았다 열면 1 × 300 둘(각 75점)이 된다. 명세 §6 이 «의도된 채찍»이라 한 감점이 한 줄로 사라진다. 공짜로 다시 열 수 있는 스코프는 이름공간 계열뿐이다.

### 4.2 합산

- **머리 줄 판정:** 블록의 머리 줄(§2.2)의 `code` 가 `namespace 이름{`, `inline namespace 이름{`, `namespace{`, `namespace a::b{`, `extern "C"{`, `extern "C++"{` 꼴이면 이름공간 계열 블록이다. 규약 §5.4 가 여는 중괄호를 줄 끝에 세워 주므로 줄 하나만 보면 된다. `code` 는 주석이 지워져 있어 주석 속 `namespace` 에 속지 않는다.
- **열쇠:** (깊이, 바깥 이름공간부터의 경로). `inline` 은 경로에서 뺀다. 익명 이름공간은 빈 이름으로 같은 열쇠가 된다.
- **합치는 대상:** 이름공간이 직접 연 블록(그 깊이 k 블록)만 합친다. L = ΣL, a = k · ΣL, 구간은 모두 담는다. 그 안의 더 깊은 블록은 그대로 둔다.
- **판정에 실패하면** 합치지 않는다. 틀려도 점수를 후하게 주는 쪽으로만 틀린다.
- 합산은 파일 안에서만 한다. 파일을 나누는 것은 구조를 실제로 바꾸는 일이다.

### 4.3 에이전트 할 일에서 빼기 [결정 10]

이름공간 계열 블록(`scope` 가 빈 글이 아닌 블록)은 `--against` 의 손댄 블록 목록과 손댄 블록 수, 그리고 나중의 게이트 판정에서 뺀다. 빚은 파일·합계 줄에 그대로 든다. 이름공간 안의 함수를 고치면 이름공간 블록의 해시는 늘 바뀌므로, 빼지 않으면 모든 작업에서 같은 큰 블록이 맨 위에 올라온다. «이름공간 안에서는 선언만, 정의는 바깥에서» 라는 방향은 파일 빚과 래퍼의 지침이 맡는다.

### 4.4 다른 공짜 쪼개기

| 길 | 막히는가 |
|---|---|
| `extern "C"{ … }` 를 닫았다 다시 연다 | §4.2 로 막힌다 |
| 익명 이름공간을 여러 번 연다 | §4.2 로 막힌다 |
| 0열 전처리 지시문·주석·빈 줄 | §3.3 으로 막힌다 |
| 접근 지정자를 한 번 더 적는다 | §3.2 로 막힌다(투명한 줄) |
| `case` 라벨을 끼워 넣는다 | 막지 않는다. `-Wextra` 의 낙하 경고와 검수에 맡긴다 |
| 쓰지 않는 goto 라벨을 넣는다 | 규약 §3 이 `goto` 와 레이블을 금한다. sak 층이 막는다 |
| 몸통을 여러 줄 매크로로 옮긴다 | 막지 못한다. 매크로 줄 수(§3.5)로 드러낸다 |
| 파일을 둘로 나눈다 | 막지 않는다 |

## 5. 알고리즘

1. **분류:** 줄마다 `Line_info{kind, depth, code}` 를 정한다(§3). 앞에서 한 번 훑어 종류와 코드 줄 깊이를, 앞뒤로 한 번씩 더 훑어 투명한 줄의 깊이를 정한다. O(전체 글자 수).
2. **블록 열거:** 코드 줄만 차례로 보는 단조 스택. 스택의 j 번째 칸은 깊이 j+1 블록이 열린 코드 줄이다. 코드 줄의 깊이가 d 일 때 스택이 d 보다 높으면 높은 것부터 꺼내 블록을 내고, 낮으면 d 가 될 때까지 넣는다. L 은 코드 줄의 차례 번호의 차이로 얻는다. 넣을 때 바깥 칸의 `anchor` 와 이름공간 경로를 이어받는다. O(코드 줄 수 + 블록 수).
3. **해시:** 블록마다 안의 코드 줄 `code` 를 이어 FNV-1a 로 해시한다. O(A).
4. **합산:** 이름공간 계열 블록을 열쇠별로 합친다(§4.2).
5. **채점:** 블록마다 a = k · L, r = (a/a₀)ᵖ, s = 100 − 100r, debt = 100 · cells · r. 총점은 100 − Debt / A, A = 0 이면 100.
6. **정렬:** 블록은 (첫 줄, 깊이) 차례로 담고, 목록은 빚 내림차순, 같으면 경로·첫 줄 오름차순. 출력이 실행마다 같다.

수치는 이렇게 다룬다.

- 칸 수와 넓이는 `std::size_t`, 점수와 빚은 `double`. 지수는 `std::pow`.
- 출력은 소수 둘째 자리 고정이다. 명세 §4.1 표의 값(99.75, 98.22, 93.75, 75.00, 0.00, −300.00)이 그대로 나온다. 반올림 결과가 `-0.00` 이면 `0.00` 으로 찍는다.

## 6. 빚·집계·기준선 비교

### 6.1 빚 [결정 4]

총점은 평균이라 얕고 짧은 코드를 덧붙이면 오른다. 예: A = 1000, Debt = 20000(80점)에 얕은 칸 1000 을 붙이면 빚은 250 늘지만 총점은 89.9 가 된다. 그래서 판정은 나누지 않은 빚으로 한다.

- 빚은 더하기만 되는 양이다. 코드를 덧붙여서 줄일 수 없고, 파일끼리·실행끼리 그대로 견줄 수 있다.
- debt = 100 · L · (k·L / a₀)² 이라 L 의 세제곱으로 자란다. 블록을 반으로 가르면 빚이 1/4 이 된다. 의도된 것이다. **[결정 4]**

### 6.2 집계

여러 파일의 합계는 빚의 합과 칸 수의 합으로 낸다.

	Debt(합계)  = Σ(파일) Debt
	Score(합계) = 100 − Debt(합계) / Σ(파일) A

칸 가중 평균(v0 §6 의 안)과 같은 값이다. 파일 점수의 산술평균은 쓰지 않는다 — 작은 파일을 많이 만들면 평균이 오른다.

### 6.3 기준선 비교 [결정 6·10, 구현]

**블록의 신원은 (깊이, 코드 줄 내용의 해시)다.**

- 해시에 드는 글은 블록 안 코드 줄의 `code` 다. 행 머리 백문자, 투명한 줄, 줄 끝 주석은 들지 않고, **리터럴 밖 공백을 정규화**해 서식만 고친 줄(`f( a )` → `f(a)`, `a+b` → `a + b`)은 같은 글이 된다. **[결정 6 추가]**
- 지금 파일의 블록 가운데 같은 신원이 기준선에 남아 있으면 **그대로**, 없으면 **손댄 블록**이다. 같은 신원이 여럿이면 개수로 짝짓는다(먼저 나온 것부터).
- 블록은 머리 줄(함수 서명 등)을 포함하지 않으므로 함수 이름만 바꾼 것, 위치만 옮긴 것, 주석·빈 줄만 고친 것은 «그대로»로 나온다. 단, 그 함수를 감싼 클래스 몸통처럼 머리 줄을 안에 품은 바깥 블록은 손댄 블록(`same`)이 된다.
- 안쪽 블록을 고치면 그것을 감싼 바깥 블록도 손댄 블록이 된다. 바깥 블록의 길이가 바뀌었을 수 있으므로 맞는 동작이다.

**짝짓기와 상태.** 손댄 블록의 기준선 짝은 **(anchor, 같은 anchor 안의 순번)** 이 같은 기준선 블록이다. anchor 는 (깊이, 바깥 블록들의 머리 줄 글, 자기 머리 줄 글)의 해시다. 짝이 있으면 넓이를 견주어 `grown`·`shrunk`·`same`, 없으면 `new` 다. 짝짓기는 설명을 위한 것이고, 파일 빚의 차이는 짝짓기 없이도 정확하다.

	ΔDebt = Σ(손댄 블록) debt − Σ(사라진 기준선 블록) debt

«사라진 기준선 블록»은 지금의 «그대로» 블록과 신원으로 짝지어지지 않고 남은 기준선 블록이다. 손대지 않은 블록은 양쪽에서 같은 L 과 깊이를 가지므로 지워진다. JSON 의 `removed[]` 가 이 목록이다.

**에이전트 목록에서 빼기.** 이름공간 계열 블록은 손댄 블록 목록·수에서 빠진다(§4.3). 위 등식에는 그대로 든다.

**`--against` 를 Indentangle 안에 두는 이유** — 양쪽을 같은 a₀·p 와 같은 분류기로 재는 것이 보장되고, 읽을 형식이 없어 JSON 해석기가 필요 없다. git 은 래퍼가 맡는다.

## 7. 테스트 계획

| 종류 | 자리 | 내용 |
|---|---|---|
| 단위 시험 | `test/cases/Test_*.cpp` (How2use, 줄 목록을 문자열 리터럴로) | `Test_Block_Score`, `Test_Profile`, `Test_Blocks`, `Test_Score`, `Test_Holes`, `Test_Range`, `Test_Aggregate`, `Test_Census`, `Test_Compare` |
| 고정 파일 | `test/fixtures/<경우>/…*.in` | 확장자를 `.in` 으로 두어 `sak -r test` 와 Indentangle 의 폴더 훑기에 걸리지 않게 하고, 시험 실행기가 빌드 폴더에 `.in` 을 뗀 이름으로 풀어 쓴다 |
| 전후 쌍 | `test/fixtures/<경우>/base/…`, `…/now/…` | `--against` 시험 |
| 골든 출력 | `test/fixtures/<경우>/expected.txt` | 지은 실행 파일의 stdout 과 바이트 대조(CTest). `args.txt` 에 인자를 한 줄에 하나씩 둔다 |
| 명령줄 오류 | `test/fixtures/cli_*/` | `expected_exit.txt` 와 `expected_stderr.txt` 를 함께 대조 |
| JSON | CTest | `--json` 출력을 `python3 -m json.tool` 로 읽는다(파이썬이 있을 때) |
| 불변식 | 단위 시험 | Σ L = A, Σ debt(b) = Debt, Score = 100 − Debt / A, 파일 빚의 합 = 합계 빚, 투명한 줄을 넣고 빼도 모든 값이 같다, ΔDebt 재구성 |
| 자기 적용 | CTest | Indentangle 의 소스를 재어 음수 점수 블록이 없다 |

모든 시험을 `-Wall -Wextra` 와 `-fsanitize=address,undefined` 빌드에서 각각 돌린다.

## 8. CMake 구성 [결정 8]

| 타깃 | 종류 | 자리 |
|---|---|---|
| `indentangle_lib` | 정적 라이브러리 | `lib/CMakeLists.txt`. `include/` 를 PUBLIC 으로 연다 |
| `indentangle` | 실행 파일 | `app/CMakeLists.txt`. `indentangle_lib` 에 링크 |
| `indentangle_test` | 실행 파일 | `test/CMakeLists.txt`. How2use v2.4.0 을 FetchContent 로 받는다 |

- **옵션:** `BUILD_INDENTANGLE_TEST_PROJ`, 기본 OFF. 평소 빌드가 네트워크를 타지 않는다.
- **오프라인:** `-DFETCHCONTENT_SOURCE_DIR_HOW2USE=<How2use 클론>` 으로 로컬 클론을 쓴다(sak_test 와 같은 길). 빌드 파일에 이 기계의 절대 경로는 없다.
- **경고:** `-Wall -Wextra -Wpedantic -Werror`, MSVC 는 `/utf-8 /W4 /WX`. sak 과 같다. How2use 는 제외한다.
- **출력 자리:** 실행 파일을 빌드 폴더 바로 아래에 둔다(sak 과 같다).
- **프리셋:** `CMakePresets.json` 은 두지 않는다. **[결정 8]**

## 9. 단계

| 단계 | 넣는 것 | 끝났다는 증거 |
|---|---|---|
| **M0 결정** | 이 문서(v1) | §10 이 비었다 |
| **M1 MVP** | `Profile`, `Blocks`, `Evaluate`, 함수 수, 파일·폴더·`-r` 대상, quickfix 출력, `--top` | 명세 표의 여섯 값. 투명한 줄 구멍 시험에서 넣기 전후의 빚이 같다. 자기 소스에 `sak -r` 이 0. 자기 소스를 잰 출력이 두 번 돌려 같다 |
| **M2 구멍 2차와 실측** | 이름공간·`extern "C"` 합산, `-b`, 매크로 줄 수, `--a0`·`--p` | 합산·매크로 구멍 시험. §11 의 실측 표 |
| **M3 에이전트 출력** | 블록 해시(공백 정규화), `Compare`, `--against`, 상태 낱말, `--json`, 이름공간 블록 빼기 | 주석·빈 줄만 고침 → 손댄 블록 0, 이름만 바꿈 → 0, 함수 통째 이동 → 0, 한 줄 추가 → 그 블록과 바깥 블록만 `grown`, ΔDebt 재구성, `--json` 이 표준 해석기로 읽힌다 |
| **M4 보고 단계 시운전** | 래퍼(저장소 밖)에 물려 실제 에이전트 작업에 쓴다 | 소유자가 보고를 본다 |
| **M5 막는 단계** | `--gate`, 종료 코드 1, 바닥 넓이 150 | M4 뒤 소유자가 넘어가기로 정했을 때만 |
| 미룸 | 보정 모드(a₀·p 를 바꿔 기준 코드와 나쁜 예의 곡선 견주기), 시각화 | — |

## 10. 여쭐 것

없음. v0 의 열두 가지는 2026-12-01 결정으로 모두 닫혔다.

| v0 §10 | 닫은 결정 |
|---|---|
| 1 대상 여럿 | 결정 7 — 받는다 |
| 2 종료 코드 | 결정 7 — 0 / 1(`--gate` 몫) / 2 |
| 3 `-b` 의 점수 정의 | 결정 7 — 블록은 파일 전체, 범위 안 칸만 투표 |
| 4 투명한 줄 | 결정 1 — 블록을 잇되 L·A 에서 뺀다 |
| 5 이어쓰기와 IIFE +2 | 결정 5 — 쓰인 깊이대로, 비중은 §11 |
| 6 라벨 | 결정 2 — 접근 지정자는 투명, `case`·`default` 는 그대로 |
| 7 이름공간 합산 | 결정 3 — 넣는다. 결정 10 — 할 일 목록에서는 뺀다 |
| 8 프로젝트 점수 | 결정 4 — 판정은 빚의 합, 총점은 요약 |
| 9 `--top` 기본값 | 결정 7 — 10 |
| 10 이름 `idt` 등 | 결정 8 |
| 11 `CMakePresets.json` | 결정 8 — 두지 않는다 |
| 12 자기 검사에 쓸 sak | 결정 8 — sak main |

## 11. 실측 (M2)

M2 에서 채운다.
