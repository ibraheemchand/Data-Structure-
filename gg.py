"""
Download Data Structures final exams (MIT, Stanford, Princeton, Berkeley,
Harvard, IIT Kharagpur) and merge them into one PDF with a bookmark per exam.

Usage:
    pip install requests pypdf
    python merge_ds_exams.py

Output: Data_Structures_Final_Exams_Compiled.pdf (next to this script).
PDFs that fail to download are skipped and listed at the end.
"""

import io
import sys
import time
from pathlib import Path

import requests
from pypdf import PdfReader, PdfWriter

EXAMS = [
    # (University, Bookmark title, URL)
    ("Princeton", "COS 226 Fall 2019 Final - Solutions",
     "https://www.cs.princeton.edu/courses/archive/fall25/cos226/exams/fin-f19-sol.pdf"),
    ("Princeton", "COS 226 Fall 2024 Final - Solutions",
     "https://www.cs.princeton.edu/courses/archive/fall25/cos226/exams/fin-f24-sol.pdf"),
    ("Princeton", "COS 226 Spring 2023 Final - Solutions",
     "https://www.cs.princeton.edu/courses/archive/fall25/cos226/exams/fin-s23-sol.pdf"),
    ("Princeton", "COS 226 Spring 2022 Final - Solutions",
     "https://www.cs.princeton.edu/courses/archive/spring22/cos226/exams/fin-s22-sol.pdf"),

    ("UC Berkeley", "CS 61B Spring 2018 Final (version A)",
     "https://tbp.studentorg.berkeley.edu/exams/6515/download"),
    ("UC Berkeley", "CS 61B Spring 2018 Final (version B)",
     "https://tbp.studentorg.berkeley.edu/exams/6516/download"),
    ("UC Berkeley", "CS 61B Spring 2019 Final",
     "https://tbp.studentorg.berkeley.edu/exams/6675/download"),
    ("UC Berkeley", "CS 61B Spring 2016 Final - Solutions",
     "https://hkn.eecs.berkeley.edu/examfiles/cs61b_sp16_f_sol.pdf"),
    ("UC Berkeley", "CS 61B Fall 2016 Final",
     "https://inst.eecs.berkeley.edu/~cs61b/fa19/samples/f2016/final/final.pdf"),

    ("MIT", "6.006 Fall 2011 Final",
     "https://ocw.mit.edu/courses/6-006-introduction-to-algorithms-fall-2011/c316e062020649db5cda5785036c6fb8_MIT6_006F11_final.pdf"),
    ("MIT", "6.006 Fall 2010 Final",
     "https://courses.csail.mit.edu/6.006/fall10/exams/final.pdf"),
    ("MIT", "6.006 Fall 2008 Final",
     "https://courses.csail.mit.edu/6.006/oldquizzes/quizzes/final-f2008.pdf"),

    ("Stanford", "CS106B Autumn 2026 Practice Final",
     "https://web.stanford.edu/class/archive/cs/cs106b/cs106b.1272/assessments/3-final/PracticeFinalExam-AUT26.pdf"),
    ("Stanford", "CS106B Autumn 2026 Practice Final - Solutions",
     "https://web.stanford.edu/class/archive/cs/cs106b/cs106b.1272/assessments/3-final/PracticeFinalExamSolutions-AUT26.pdf"),
    ("Stanford", "CS106B Winter 2023 Practice Final 1",
     "https://web.stanford.edu/class/archive/cs/cs106b/cs106b.1234/assessments/2-final/practice1.pdf"),
    ("Stanford", "CS106B Winter 2024 Practice Final 4",
     "https://stanford.edu/class/archive/cs/cs106b/cs106b.1258/exams/2-endquarter/practice-final-4.pdf"),

    ("Harvard", "CSCI E-22 Data Structures Practice Final",
     "https://cscie22.sites.fas.harvard.edu/files/sections/practice_final.pdf"),
    ("Harvard", "CSCI S-111 Practice Final",
     "https://cscis111.sites.fas.harvard.edu/files/practice_final.pdf"),

    ("IIT Kharagpur", "PDS End-Sem 2014",
     "https://cse.iitkgp.ac.in/~pds/semester/2014a/endsem.pdf"),
    ("IIT Kharagpur", "PDS End-Sem 2016",
     "https://cse.iitkgp.ac.in/~pds/semester/2016a/endSem-q.pdf"),
    ("IIT Kharagpur", "PDS End-Sem 2018",
     "https://cse.iitkgp.ac.in/~pds/semester/2018a/files/endsem.pdf"),
    ("IIT Kharagpur", "PDS End-Sem Spring 2017 - Solutions",
     "https://cse.iitkgp.ac.in/~pds/semester/2017s/DSM/resources/data/PDS-Spring-2017%20End-Sem%20Test%20Solution.pdf"),
    ("IIT Kharagpur", "PDS End-Sem Spring 2025-26 - Answers",
     "https://cse.iitkgp.ac.in/~pds/current/Endsem-answers-and-grading-remarks.pdf"),
]

HEADERS = {"User-Agent": "Mozilla/5.0 (exam-merge script)"}
OUT = Path(__file__).with_name("Data_Structures_Final_Exams_Compiled.pdf")
CACHE = Path(__file__).with_name("exam_pdfs")


def fetch(url: str, dest: Path) -> bytes:
    if dest.exists() and dest.read_bytes()[:4] == b"%PDF":
        return dest.read_bytes()
    r = requests.get(url, headers=HEADERS, timeout=60, allow_redirects=True)
    r.raise_for_status()
    if not r.content.startswith(b"%PDF"):
        raise ValueError("response is not a PDF (maybe a login or HTML page)")
    dest.write_bytes(r.content)
    return r.content


def main() -> int:
    CACHE.mkdir(exist_ok=True)
    writer = PdfWriter()
    uni_bookmarks = {}
    failed = []
    added = 0

    for i, (uni, title, url) in enumerate(EXAMS, 1):
        dest = CACHE / f"{i:02d}.pdf"
        print(f"[{i:02d}/{len(EXAMS)}] {uni}: {title} ... ", end="", flush=True)
        try:
            data = fetch(url, dest)
            reader = PdfReader(io.BytesIO(data))
            if reader.is_encrypted:
                reader.decrypt("")
            start = len(writer.pages)
            for page in reader.pages:
                writer.add_page(page)
            if uni not in uni_bookmarks:
                uni_bookmarks[uni] = writer.add_outline_item(uni, start)
            writer.add_outline_item(title, start, parent=uni_bookmarks[uni])
            added += 1
            print(f"ok ({len(reader.pages)} pages)")
        except Exception as e:  # keep going on any single failure
            failed.append((uni, title, url, str(e)))
            print(f"FAILED: {e}")
        time.sleep(0.5)

    if added == 0:
        print("\nNothing downloaded; no PDF written.")
        return 1

    writer.page_mode = "/UseOutlines"  # open with the bookmark panel visible
    with open(OUT, "wb") as f:
        writer.write(f)
    print(f"\nWrote {OUT} - {added} exams, {len(writer.pages)} pages.")

    if failed:
        print("\nSkipped (open these links in a browser instead):")
        for uni, title, url, err in failed:
            print(f"  - {uni}: {title}\n    {url}\n    reason: {err}")
    return 0


if __name__ == "__main__":
    sys.exit(main())