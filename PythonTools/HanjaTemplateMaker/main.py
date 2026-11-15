
import tkinter as tk
from tkinter import messagebox, filedialog
from tkinter import ttk
from pathlib import Path
import json

# -----------------------------
# 기본 설정
# -----------------------------

CANVAS_WIDTH = 800
CANVAS_HEIGHT = 550

PREVIEW_WIDTH = 360
PREVIEW_HEIGHT = 300

root = tk.Tk()
root.title("Hanja Template Maker")
root.geometry("1250x760")

# 현재 그리고 있는 획 데이터
strokes = []
current_stroke = []

# strokes와 같은 순서로 저장되는 획 종류
stroke_types = []
current_stroke_type = 7

# C++ enum과 숫자가 반드시 일치해야 함
STROKE_TYPE_NAMES = {
    0: "HorizontalRight", #오른쪽
    1: "DiagonalDownRight", #오른쪽 아래
    2: "VerticalDown", # 아래
    3: "DiagonalDownLeft",# 왼쪽 아래
    4: "HorizontalLeft",# 왼쪽
    5: "DiagonalUpLeft",# 왼쪽 위
    6: "VerticalUp",# 위
    7: "DiagonalUpRight", #오른쪽 위
    8: "Corner", #ㄱ자
    9: "Closed", #네모
    10: "Unknown" #알 수 없음
}
    

 
# 저장된 샘플 데이터
samples = []

# 현재 열려 있는 JSON 파일 경로
current_file = None

# -----------------------------
# 화면 구성
# -----------------------------

# -----------------------------
# 한자 정보 입력 영역 (수정)
# -----------------------------
info_frame = tk.Frame(root)
info_frame.pack(fill="x", padx=10, pady=8)

tk.Label(info_frame, text="Character ID").pack(side="left")
id_entry = tk.Entry(info_frame, width=8)
id_entry.insert(0, "0")
id_entry.pack(side="left", padx=5)


tk.Label(info_frame, text="Character").pack(side="left")
name_entry = tk.Entry(info_frame, width=8)
name_entry.insert(0, "水")
name_entry.pack(side="left", padx=5)

tk.Label(info_frame, text="File name").pack(side="left")
filename_entry = tk.Entry(info_frame, width=15)
filename_entry.insert(0, "water")
filename_entry.pack(side="left", padx=5)


"""# 다음에 그릴 획의 종류 선택
tk.Label(info_frame, text="Next Stroke Type").pack(side="left", padx=(15, 3))
stroke_type_var = tk.StringVar(value="7 - Unknown")
stroke_type_combo = ttk.Combobox(
    info_frame,
    textvariable=stroke_type_var,
    values=[f"{number} - {name}" for number, name in STROKE_TYPE_NAMES.items()],
    state="readonly",
    width=18
)
stroke_type_combo.pack(side="left", padx=5)

tk.Label(
    root,
    text=(
        "획을 그리기 전에 종류를 선택하세요. 선택한 종류는 다음 한 획에 적용됩니다.\\n"
        "0=Horizontal, 1=Diagonal, 2=Vertical, 3=Closed, "
        "4=Corner, 5=Hook, 6=Dot, 7=Unknown"
    ),
    justify="left",
    anchor="w"
).pack(fill="x", padx=12, pady=(0, 6))
"""
# 기존 콤보박스를 지우고, 획 종류를 한 번에 입력받는 Entry로 변경
tk.Label(info_frame, text="Stroke Types (e.g. 1 2 1 2)").pack(side="left", padx=(10, 3))
stroke_types_entry = tk.Entry(info_frame, width=15)
stroke_types_entry.insert(0, "10")  # 기본값
stroke_types_entry.pack(side="left", padx=5)

tk.Label(
    root,
    text=(
       
        "0=HorizontalRight, 1=DiagonalDownRight, 2=VerticalDown, 3=DiagonalDownLeft, 4=HorizontalLeft, 5=DiagonalUpLeft, 6=VerticalUp, 7=DiagonalUpRight, 8=Corner, 9=Closed, 10=Unknown"
    ),
    justify="left",
    anchor="w"
).pack(fill="x", padx=12, pady=(0, 6))

# [추가] 엔터 키를 쳤을 때 입력을 완료 처리하는 함수 바인딩
def finish_stroke_types(event=None):
    # 포커스를 메인 윈도우나 다른 곳으로 돌려주어 입력 상태를 해제함
    root.focus()
    # 필요하다면 입력 완료되었다는 피드백을 상태바에 띄울 수도 있음
    status_label.config(text="Stroke types updated. Ready to draw or add sample.")

stroke_types_entry.bind("<Return>", finish_stroke_types)

# 전체 작업 영역
main_frame = tk.Frame(root)
main_frame.pack(fill="both", expand=True, padx=10)

# 왼쪽: 직접 그리는 캔버스
draw_frame = tk.LabelFrame(
    main_frame,
    text="Drawing Canvas"
)
draw_frame.pack(side="left", padx=5)

canvas = tk.Canvas(
    draw_frame,
    width=CANVAS_WIDTH,
    height=CANVAS_HEIGHT,
    bg="white"
)
canvas.pack()


# 오른쪽: 샘플 미리보기 및 목록
right_frame = tk.Frame(main_frame)
right_frame.pack(side="left", fill="y", padx=10)

preview_frame = tk.LabelFrame(
    right_frame,
    text="Sample Preview"
)
preview_frame.pack(fill="x", pady=5)

preview_canvas = tk.Canvas(
    preview_frame,
    width=PREVIEW_WIDTH,
    height=PREVIEW_HEIGHT,
    bg="white"
)
preview_canvas.pack(padx=5, pady=5)


list_frame = tk.LabelFrame(
    right_frame,
    text="Saved Samples"
)
list_frame.pack(fill="both", expand=True, pady=5)

sample_list = tk.Listbox(
    list_frame,
    width=45,
    height=15
)
sample_list.pack(fill="both", expand=True, padx=5, pady=5)


# 상태 표시
status_label = tk.Label(
    root,
    text="Ready | Samples: 0",
    anchor="w"
)
status_label.pack(fill="x", padx=10, pady=5)

# -----------------------------
# 좌표 정규화
# -----------------------------

def normalize_strokes(input_strokes):

    normalized = []

    for stroke in input_strokes:

        normalized_stroke = []

        for x, y in stroke:

            nx = round(x / CANVAS_WIDTH, 6)
            ny = round(y / CANVAS_HEIGHT, 6)

            normalized_stroke.append([nx, ny])

        normalized.append(normalized_stroke)

    return normalized


# -----------------------------
# 그림 그리기
# -----------------------------


def start_stroke(event):
    global current_stroke
    current_stroke = [(event.x, event.y)]
    # 더 이상 획 시작할 때 콤보박스 값을 읽어와서 고정할 필요가 없음!
def draw_stroke(event):

    if not current_stroke:
        return

    previous_x, previous_y = current_stroke[-1]

    current_stroke.append((event.x, event.y))

    canvas.create_line(
        previous_x,
        previous_y,
        event.x,
        event.y,
        fill="black",
        width=3,
        capstyle=tk.ROUND,
        smooth=True
    )
def end_stroke(event):
    global current_stroke
    if current_stroke:
        strokes.append(current_stroke)
        current_stroke = []

canvas.bind("<Button-1>", start_stroke)
canvas.bind("<B1-Motion>", draw_stroke)
canvas.bind("<ButtonRelease-1>", end_stroke)



    
# -----------------------------
# 캔버스 초기화
# -----------------------------

def clear_canvas():

    global strokes, current_stroke, stroke_types

    strokes = []
    current_stroke = []
    stroke_types = []

    canvas.delete("all")

    status_label.config(
        text=f"Ready | Samples: {len(samples)}"
    )



# -----------------------------
# 샘플 추가
# -----------------------------

def add_sample():
    if not strokes:
        messagebox.showwarning(
            "Warning",
            "먼저 한자를 그려주세요."
        )
        return

    sample_id = max(
        [sample.get("sample_id", -1) for sample in samples],
        default=-1
    ) + 1

    # 입력창(stroke_types_entry)에서 텍스트를 가져와서 숫자 리스트로 파싱
    raw_types_text = stroke_types_entry.get().strip()
    
    # 콤마나 공백 기준으로 분리
    import re
    tokens = re.split(r'[\s,]+', raw_types_text)
    
    parsed_types = []
    try:
        parsed_types = [int(t) for t in tokens if t]
    except ValueError:
        pass

    # 만약 사용자가 적은 타입 개수가 실제 그린 획 개수와 다를 경우 보정 또는 에러 처리
    # 개수가 모자라면 마지막 타입으로 채우거나, 남으면 자르거나, 기본값(7)로 채움
    actual_stroke_count = len(strokes)
    
    if len(parsed_types) < actual_stroke_count:
        # 모자란 만큼 마지막 타입 혹은 7로 패딩
        default_val = parsed_types[-1] if parsed_types else 7
        parsed_types.extend([default_val] * (actual_stroke_count - len(parsed_types)))
    elif len(parsed_types) > actual_stroke_count:
        # 획수보다 많으면 초과분 자름
        parsed_types = parsed_types[:actual_stroke_count]

    sample = {
        "sample_id": sample_id,
        "stroke_count": actual_stroke_count,
        "strokes": normalize_strokes(strokes),
        "stroke_types": parsed_types
    }

    samples.append(sample)
    
    # 다음 입력을 위해 strokes 초기화 (기존 코드에 있던 stroke_types 전역 배열 처럼 동기화)
    strokes.clear()

    clear_canvas()

    refresh_sample_list(
        selected_index=len(samples) - 1
    )

    status_label.config(
        text=f"Sample {sample_id} added | Samples: {len(samples)}"
    )



# -----------------------------
# 샘플 목록 갱신
# -----------------------------

def refresh_sample_list(selected_index=None):

    sample_list.delete(0, tk.END)

    for sample in samples:

        point_count = sum(
            len(stroke)
            for stroke in sample["strokes"]
        )

        type_summary = ", ".join(
            str(value) for value in sample.get(
                "stroke_types", [7] * len(sample["strokes"])
            )
        )

        text = (
            f"Sample {sample['sample_id']} | "
            f"Strokes: {sample['stroke_count']} | "
            f"Points: {point_count} | "
            f"Types: [{type_summary}]"
        )

        sample_list.insert(tk.END, text)

    if selected_index is not None and samples:

        sample_list.selection_clear(0, tk.END)
        sample_list.selection_set(selected_index)
        sample_list.activate(selected_index)

        show_selected_sample()

  # -----------------------------
# 선택한 샘플 미리보기
# -----------------------------

def draw_preview(sample):

    preview_canvas.delete("all")

    # 원본 캔버스 비율을 유지하면서 미리보기 크기에 맞춤
    scale = min(
        (PREVIEW_WIDTH - 40) / CANVAS_WIDTH,
        (PREVIEW_HEIGHT - 40) / CANVAS_HEIGHT
    )

    offset_x = (PREVIEW_WIDTH - CANVAS_WIDTH * scale) / 2
    offset_y = (PREVIEW_HEIGHT - CANVAS_HEIGHT * scale) / 2

    for stroke in sample["strokes"]:

        points = []

        for x, y in stroke:

            px = offset_x + x * CANVAS_WIDTH * scale
            py = offset_y + y * CANVAS_HEIGHT * scale

            points.append((px, py))

        if len(points) == 1:

            x, y = points[0]

            preview_canvas.create_oval(
                x - 2, y - 2,
                x + 2, y + 2,
                fill="black"
            )

        elif len(points) >= 2:

            flat_points = []

            for x, y in points:
                flat_points.extend([x, y])

            preview_canvas.create_line(
                *flat_points,
                fill="black",
                width=3,
                capstyle=tk.ROUND,
                joinstyle=tk.ROUND,
                smooth=True
            )


def show_selected_sample(event=None):

    selection = sample_list.curselection()

    if not selection:
        return

    index = selection[0]

    sample = samples[index]

    draw_preview(sample)


sample_list.bind(
    "<<ListboxSelect>>",
    show_selected_sample
)


# -----------------------------
# JSON 저장
# -----------------------------

def save_template():

    global current_file

    # 아직 샘플로 추가하지 않은 그림이 있으면 추가
    if strokes:
        add_sample()

    if not samples:

        messagebox.showwarning(
            "Warning",
            "저장할 샘플이 없습니다."
        )
        return  
    
    try:
        character_id = int(id_entry.get())

        character_name = name_entry.get().strip()
        file_name = filename_entry.get().strip()

        if not character_name or not file_name:
            raise ValueError

        invalid_chars = '<>:"/\\|?*'

        if any(char in invalid_chars for char in file_name):
            raise ValueError

    except ValueError:

        messagebox.showerror(
            "Error",
            "Character ID, Character, File name을 확인해주세요."
        )
        return

    data = {
        "character_id": character_id,
        "character_name": character_name,
        "coordinate_space": "canvas_normalized_0_to_1",
        "canvas_size": [CANVAS_WIDTH, CANVAS_HEIGHT],
        "sample_count": len(samples),
        "samples": samples
    }

    # 새 파일이라면 저장 위치 선택
    if current_file is None:

        save_path = filedialog.asksaveasfilename(
            initialdir=Path(__file__).resolve().parent / "templates",
            initialfile=f"{file_name}.json",
            defaultextension=".json",
            filetypes=[("JSON files", "*.json")]
        )

        if not save_path:
            return

        current_file = Path(save_path)

    try:

        current_file.parent.mkdir(
            parents=True,
            exist_ok=True
        )

        with open(current_file, "w", encoding="utf-8") as file:

            json.dump(
                data,
                file,
                ensure_ascii=False,
                indent=4
            )

        status_label.config(
            text=f"Saved: {current_file.name} | Samples: {len(samples)}"
        )

        messagebox.showinfo(
            "Success",
            f"JSON 저장 완료!\n{current_file}"
        )

    except Exception as error:

        messagebox.showerror(
            "Save Error",
            str(error)
        )

# -----------------------------
# JSON 불러오기
# -----------------------------

def load_template():

    global samples, current_file

    file_path = filedialog.askopenfilename(
        initialdir=Path(__file__).resolve().parent / "templates",
        filetypes=[("JSON files", "*.json")]
    )

    if not file_path:
        return

    try:

        with open(file_path, "r", encoding="utf-8") as file:
            data = json.load(file)

        # 여러 샘플을 가진 현재 JSON 형식
        if "samples" in data:

            loaded_samples = data["samples"]

        # 이전 버전의 단일 샘플 JSON도 지원
        elif "strokes" in data:

            loaded_samples = [{
                "sample_id": 0,
                "stroke_count": data["stroke_count"],
                "strokes": data["strokes"],
                "stroke_types": data.get(
                    "stroke_types", [7] * len(data["strokes"])
                )
            }] 

        else:

            raise ValueError("올바른 한자 JSON 파일이 아닙니다.")

        # 구버전 JSON에 종류 정보가 없으면 Unknown(7)로 채움
        for sample in loaded_samples:
            stroke_count = len(sample.get("strokes", []))
            loaded_types = sample.get("stroke_types")

            if loaded_types is None or len(loaded_types) != stroke_count:
                sample["stroke_types"] = [7] * stroke_count

            sample["stroke_count"] = stroke_count

        samples = loaded_samples

        current_file = Path(file_path)

        id_entry.delete(0, tk.END)
        id_entry.insert(0, str(data["character_id"]))

        name_entry.delete(0, tk.END)
        name_entry.insert(0, data["character_name"])

        filename_entry.delete(0, tk.END)
        filename_entry.insert(0, current_file.stem)

        clear_canvas()

        refresh_sample_list(
            selected_index=0 if samples else None
        )

        status_label.config(
            text=f"Loaded: {current_file.name} | Samples: {len(samples)}"
        )

        messagebox.showinfo(
            "Success",
            f"{data['character_name']} 불러오기 완료!"
        )

    except Exception as error:

        messagebox.showerror(
            "Load Error",
            str(error)
        )
# -----------------------------
# 새 한자 시작
# -----------------------------

def new_template():

    global samples, current_file

    confirm = messagebox.askyesno(
        "New Template",
        "현재 작업을 초기화하고 새로운 한자를 만드시겠습니까?"
    )

    if not confirm:
        return

    samples = []
    current_file = None

    id_entry.delete(0, tk.END)
    id_entry.insert(0, "0")

    name_entry.delete(0, tk.END)
    name_entry.insert(0, "")

    filename_entry.delete(0, tk.END)
    filename_entry.insert(0, "")

    clear_canvas()

    refresh_sample_list()

    preview_canvas.delete("all")

    status_label.config(
        text="New Template | Samples: 0"
    )


# -----------------------------
# 버튼
# -----------------------------

button_frame = tk.Frame(root)
button_frame.pack(fill="x", padx=10, pady=8)

tk.Button(
    button_frame,
    text="New Template",
    command=new_template,
    width=15
).pack(side="left", padx=5)

tk.Button(
    button_frame,
    text="Clear Canvas",
    command=clear_canvas,
    width=15
).pack(side="left", padx=5)

tk.Button(
    button_frame,
    text="Add Sample",
    command=add_sample,
    width=15
).pack(side="left", padx=5)

tk.Button(
    button_frame,
    text="Load JSON",
    command=load_template,
    width=15
).pack(side="left", padx=5)

tk.Button(
    button_frame,
    text="Save JSON",
    command=save_template,
    width=15
).pack(side="left", padx=5)


root.mainloop()