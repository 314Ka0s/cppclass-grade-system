#include "TeacherService.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>

using namespace std;

static string escapeHtmlText(const string& value) {
    string escaped;
    for (char letter : value) {
        switch (letter) {
            case '&': escaped += "&amp;"; break;
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            default: escaped += letter; break;
        }
    }
    return escaped;
}

static void writeScoreCharts(ostream& output, const string& class_id, const string& course_id,
                             const ClassCourseStatistics& stats) {
    output << R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Class grade charts</title>
<style>
  * { box-sizing: border-box; }
  body { margin: 0; padding: clamp(16px, 5vw, 52px); color: #17253a;
    background: #f2f5f8; font: 16px/1.5 system-ui, sans-serif; }
  main { max-width: 1080px; margin: auto; }
  h1, h2, p { margin: 0; }
  h1 { font-size: clamp(28px, 5vw, 40px); line-height: 1.2; }
  header p { margin-top: 8px; color: #465870; }
  dl { display: grid; grid-template-columns: repeat(auto-fit, minmax(125px, 1fr));
    gap: 12px; margin: 24px 0; }
  dl div { padding: 13px 16px; }
  dt, .range { color: #465870; font-size: 14px; }
  dd { margin: 4px 0 0; font-size: 25px; font-weight: 700; }
  .panels { display: grid; grid-template-columns: minmax(0, 0.8fr) minmax(0, 1.2fr); gap: 16px; }
  section, dl div, .empty { background: white; border: 1px solid #d9e1ea; border-radius: 12px; }
  section, .empty { padding: clamp(14px, 4vw, 24px); }
  h2 { font-size: 20px; }
  .pie { width: min(176px, 68%); aspect-ratio: 1; margin: 18px auto; border-radius: 50%; }
  .key { display: flex; justify-content: center; flex-wrap: wrap; gap: 16px; }
  .key span::before { content: ""; display: inline-block; width: 10px; height: 10px;
    border-radius: 2px; margin-right: 6px; }
  .pass::before { background: #18786f; } .fail::before { background: #a5413d; }
  .bars { display: grid; grid-template-columns: repeat(5, minmax(0, 1fr));
    gap: 6px; margin-top: 14px; text-align: center; }
  .column { min-width: 0; }
  .bar-slot { height: 160px; display: flex; flex-direction: column; align-items: center;
    justify-content: end; border-bottom: 1px solid #ccd7e4; }
  .fill { width: min(36px, 68%); background: #3955a1; border-radius: 4px 4px 0 0; }
  .bar-slot strong { margin-bottom: 4px; }
  .range { display: block; padding-top: 6px; font-size: clamp(10px, 2.5vw, 13px); }
  @media (max-width: 660px) { .panels { grid-template-columns: 1fr; } }
</style>
</head>
<body>
<main>
<header>
  <h1>Class grade distribution</h1>
)HTML";
    output << "  <p>Class " << escapeHtmlText(class_id)
           << " &nbsp; / &nbsp; Course " << escapeHtmlText(course_id) << "</p>\n"
           << "</header>\n" << fixed << setprecision(2)
           << "<dl>\n"
           << "<div><dt>Recorded</dt><dd>" << stats.graded_count << "</dd></div>\n"
           << "<div><dt>Passed</dt><dd>" << stats.pass_count << "</dd></div>\n"
           << "<div><dt>Failed</dt><dd>" << stats.fail_count << "</dd></div>\n";

    if (stats.graded_count == 0) {
        output << "</dl>\n<p class=\"empty\">No grades recorded for this class and course.</p>\n";
    } else {
        output << "<div><dt>Average</dt><dd>" << stats.average << "</dd></div>\n"
               << "<div><dt>Highest</dt><dd>" << stats.highest << "</dd></div>\n"
               << "<div><dt>Lowest</dt><dd>" << stats.lowest << "</dd></div>\n"
               << "<div><dt>Pass rate</dt><dd>" << stats.pass_rate << "%</dd></div>\n"
               << "</dl>\n<div class=\"panels\">\n"
               << "<section><h2>Pass and fail</h2>\n"
               << "<div class=\"pie\" aria-hidden=\"true\" style=\"background:conic-gradient(#18786f 0 "
               << stats.pass_rate << "%, #a5413d " << stats.pass_rate << "% 100%)\"></div>\n"
               << "<p class=\"key\"><span class=\"pass\">Passed " << stats.pass_count
               << "</span><span class=\"fail\">Failed " << stats.fail_count << "</span></p></section>\n"
               << "<section><h2>Students by score range</h2>\n<div class=\"bars\">\n";

        const string ranges[] = {"0-&lt;60", "60-&lt;70", "70-&lt;80", "80-&lt;90", "90-100"};
        int largest_band = 0;
        for (int count : stats.score_bands) {
            largest_band = max(largest_band, count);
        }

        for (int band = 0; band < 5; ++band) {
            double height = 128.0 * stats.score_bands[band] / largest_band;
            output << "<div class=\"column\"><div class=\"bar-slot\"><strong>" << stats.score_bands[band]
                   << "</strong><div class=\"fill\" style=\"height:" << height << "px\"></div></div>"
                   << "<span class=\"range\">" << ranges[band] << "</span></div>\n";
        }
        output << "</div></section></div>\n";
    }
    output << "</main>\n</body>\n</html>\n";
}

bool TeacherService::exportClassCharts(const DataStore& store, const string& username,const string& class_id,const string& course_id,string& chart_path,string& error_message) const {
    ClassCourseStatistics stats;
    if (!getClassCourseStatistics(store, username, class_id, course_id, stats, error_message)) {
        return false;
    }

    const filesystem::path export_folder = "exports/teacher";
    error_code error;
    filesystem::create_directories(export_folder, error);
    if (error) {
        error_message = "Could not create the export folder.";
        return false;
    }

    int chart_number = 1;
    filesystem::path chart_folder = export_folder / "charts_1";
    while (!filesystem::create_directory(chart_folder, error)) {
        if (error) {
            error_message = "Could not create a chart folder.";
            return false;
        }
        ++chart_number;
        chart_folder = export_folder / ("charts_" + to_string(chart_number));
    }

    const filesystem::path filename = chart_folder / "class_charts.html";
    ofstream output(filename, ios::binary);
    writeScoreCharts(output, class_id, course_id, stats);
    output.close();
    if (!output) {
        filesystem::remove(filename, error);
        filesystem::remove(chart_folder, error);
        error_message = "Could not write class charts.";
        return false;
    }

    chart_path = filename.generic_string();
    return true;
}
