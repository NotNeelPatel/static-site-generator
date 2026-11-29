// main.cpp

#include "md4c-html.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <tuple>

struct ArticleMetadata {
  std::string date;
  std::string title;
  std::string filename;
};

namespace fs = std::filesystem;

const std::string target_title = "{{ article_title }}";
const std::string target_date = "{{ article_date }}";
const std::string target_content = "{{ article_content }}";
const std::string target_toc = "{{ article_toc }}";
const std::string toc_display = "{{ toc_display }}";
const std::string target_last_updated = "{{ last_updated }}";
const std::string target_latest = "{{ latest }}";
const std::string atom_date = "{{ updated }}";
const std::string atom_feed = "{{ feed }}";

std::string get_env() {
  const char *source_path_env = std::getenv("SSG_SITE_PATH");
  if (source_path_env == nullptr) {
    return "/home/neel/projects/notneelpatel.github.io/";
  }
  return std::string(source_path_env);
}

const std::string source_path_env = get_env();

bool pathExists(const fs::path &p, fs::file_status s = fs::file_status{}) {
  if (fs::status_known(s) ? fs::exists(s) : fs::exists(p))
    return true;

  std::cout << "filepath " << p << " not found!" << std::endl;
  return false;
}

static void appendHtml(const MD_CHAR *data, MD_SIZE size, void *userdata) {
  auto *output = static_cast<std::string *>(userdata);
  output->append(data, static_cast<std::size_t>(size));
}

std::string makeSlug(std::string_view title) {
  std::string slug;
  const std::string specialChars = "\"'/:;,.?!<>#@$%^&*()_+=\\";
  for (char c : title) {
    if (specialChars.find(c) != std::string::npos) {
      continue;
    } else if (std::isspace(c)) {
      slug += "-";
    } else {
      slug += (char)std::tolower(c);
    }
  }
  return slug;
}

void copyDirectory(fs::path input_path, fs::path output_path) {

  if (!(pathExists(input_path))) {
    throw std::runtime_error("Copy Directory Error: Input path " +
                             input_path.string() + " not found");
  }

  fs::copy(input_path, output_path,
           fs::copy_options::recursive | fs::copy_options::update_existing);
}

std::string readFile(fs::path path) {
  std::ifstream read_file(path);
  if (!read_file) {
    throw std::runtime_error("Could not open file: " + path.string());
  }
  std::string data((std::istreambuf_iterator<char>(read_file)),
                   std::istreambuf_iterator<char>());
  return data;
}

void writeFile(std::string_view data, fs::path path) {
  std::ofstream file(path);
  if (!file) {
    throw std::runtime_error("Could not open file: " + path.string());
  }
  if (file.is_open()) {
    file << data;
    file.close();
  }
  if (!file) {
    throw std::runtime_error("Error writing file: " + path.string());
  }
}

std::tuple<std::string, std::string> addTableOfContents(std::string_view html) {

  constexpr std::string_view header_start = "<h";
  constexpr std::string_view header_end = "</h";

  std::size_t pos = 0;
  std::string result = "";
  std::string html_toc_content = "";

  while (true) {
    const std::size_t tag_pos = html.find(header_start, pos);
    if (tag_pos == std::string_view::npos) {
      break;
    }

    const std::size_t level_pos = tag_pos + header_start.size();
    if (level_pos >= html.size()) {
      break;
    }

    // Check if this is a header or not (ex, could be a <hr/>)
    const char level_char = html[level_pos];
    const int header_level = level_char - '0';

    const bool valid_level = (header_level >= 3 && header_level <= 5);
    const bool has_closing_bracket =
        (level_pos + 1 < html.size() && html[level_pos + 1] == '>');

    if (!valid_level || !has_closing_bracket) {
      result.append(html.substr(pos, level_pos - pos));
      pos = level_pos;
      continue;
    }

    const std::size_t content_start = level_pos + 2;
    const std::size_t close_tag_pos = html.find(header_end, content_start);
    if (close_tag_pos == std::string_view::npos) {
      break;
    }

    const std::size_t close_tag_end = html.find('>', close_tag_pos);
    if (close_tag_end == std::string_view::npos) {
      break;
    }

    const std::string_view header_title =
        html.substr(content_start, close_tag_pos - content_start);
    const std::string slug = makeSlug(header_title);
    const std::string html_slug = std::format("<h{0} id=\"{1}\">{2}</h{0}>",
                                              header_level, slug, header_title);

    result.append(html.substr(pos, tag_pos - pos));
    result.append(html_slug);
    html_toc_content.append(
        std::format("<h{0}><a href=\"#{1}\">{2}</a></h{0}>\n", header_level + 1,
                    slug, header_title));
    pos = close_tag_end + 1;
  }

  result.append(html.substr(pos));
  return {result, html_toc_content};
}

std::string addImageCaptions(std::string_view html) {
  constexpr std::string_view alt_start = "alt=\"";
  constexpr std::string_view alt_end = "\">";
  constexpr std::string_view p_end = "</p>";

  std::size_t pos = 0;
  std::string result = "";

  while (true) {
    const auto alt_pos = html.find(alt_start, pos);
    if (alt_pos == std::string_view::npos) {
      break;
    }

    const auto caption_start_pos = alt_pos + alt_start.size();
    const auto caption_end_pos = html.find(alt_end, caption_start_pos);
    if (caption_end_pos == std::string_view::npos) {
      break;
    }

    const auto p_end_pos = html.find(p_end, caption_end_pos);
    if (p_end_pos == std::string_view::npos) {
      break;
    }

    const auto insert_caption_pos = p_end_pos + p_end.size();
    const auto caption =
        html.substr(caption_start_pos, caption_end_pos - caption_start_pos);
    const auto html_caption =
        std::format("<p class = \"caption\">{}</p>", caption);

    result.append(html.substr(pos, insert_caption_pos - pos));

    result.append(html_caption);

    pos = insert_caption_pos;
  }
  result.append(html.substr(pos));

  return result;
}

std::string createRSSEntry(ArticleMetadata m) {
  const std::string date = m.date + "T00:00:00-05:00";
  const std::string url =
      "https://notneelpatel.github.io/writings/" + m.filename;
  return std::format("<entry><title>{0}</title><link href"
                     "=\"{1}\"/><id>{1}</id><published>{2}</"
                     "published><updated>{2}</updated></entry>",
                     m.title, url, date);
}

std::string createArticleEntry(ArticleMetadata m) {
  return std::format("<p>{0} <a href=\"./writings/{1}\">{2}</a></p>", m.date,
                     m.filename, m.title);
}

ArticleMetadata processArticle(fs::directory_entry entry) {
  const fs::path site_path{source_path_env};
  const fs::path writings_out_path = site_path / "out/writings/";
  fs::create_directory(writings_out_path);

  const fs::path templates_path = site_path / "templates/writing.html";

  std::ifstream md_file(entry.path());
  const std::string markdown((std::istreambuf_iterator<char>(md_file)),
                             std::istreambuf_iterator<char>());
  fs::path html_filename(entry.path().filename());
  // parse through metadata, will do later.
  struct ArticleMetadata metadata;
  metadata.filename = html_filename.replace_extension(".html").generic_string();

  std::string html;
  const int result =
      md_html(markdown.data(), static_cast<MD_SIZE>(markdown.size()),
              appendHtml, &html, MD_DIALECT_COMMONMARK, 0);

  if (result != 0) {
    std::runtime_error("MD4C HTML error with markdown file: " +
                       metadata.filename);
  }

  // remove title and date as they are moved to another spot
  size_t header_start;
  size_t header_end;
  size_t header_size = 4;

  header_start = html.find("<h1>") + header_size;
  header_end = html.find("</h1>");
  metadata.title = html.substr(header_start, header_end - header_start);
  html.replace(header_start - header_size,
               metadata.title.size() + (2 * header_size + 1), "");

  header_start = html.find("<h3>") + 4;
  header_end = html.find("</h3>");
  metadata.date = html.substr(header_start, header_end - header_start);
  html.replace(header_start - header_size,
               metadata.date.size() + (2 * header_size + 1), "");

  const fs::path html_writing_out_path{
      std::string(writings_out_path.generic_string()) + metadata.filename};

  std::ifstream html_template_path(templates_path);
  std::string html_full((std::istreambuf_iterator<char>(html_template_path)),
                        std::istreambuf_iterator<char>());

  auto [html_content, html_toc] = addTableOfContents(html);

  size_t pos = 0;

  html_content = addImageCaptions(html_content);

  pos = html_full.find(target_content);
  html_full.replace(pos, target_content.size(), html_content);

  pos = html_full.find(target_title);
  html_full.replace(pos, target_title.size(), metadata.title);

  pos = html_full.find(target_date);
  html_full.replace(pos, target_date.size(), metadata.date);

  const std::string display_toc = html_toc.size() == 0 ? "hidden" : "";

  pos = html_full.find(toc_display);
  html_full.replace(pos, target_toc.size(), display_toc);

  pos = html_full.find(target_toc);
  html_full.replace(pos, target_toc.size(), html_toc);

  std::ofstream html_file(html_writing_out_path);
  if (html_file.is_open()) {
    html_file << html_full;
    html_file.close();

  } else
    std::cout << "cant open file" << std::endl;
  return metadata;
}

int main() {
  // First check for the website directories specified in the config
  const fs::path site_path{source_path_env};

  if (!(pathExists(site_path)))
    return 1;

  // create dir for output
  const fs::path out_path = site_path / "out";
  fs::create_directory(out_path);

  // Copy static data
  copyDirectory(site_path / "static", out_path);
  copyDirectory(site_path / "assets", out_path / "assets");
  copyDirectory(site_path / "styles", out_path / "styles");

  // Generate article posts in writings/ dir
  const fs::path writings_path = site_path / "writings";
  // std::vector<std::string> entries_list_v;
  //
  //  map of date : article entry, rss entry in reverse-chrono order
  std::map<std::string, std::tuple<std::string, std::string>,
           std::greater<std::string>>
      entries_map;

  for (const auto &entry : fs::directory_iterator(writings_path)) {
    struct ArticleMetadata metadata = processArticle(entry);
    entries_map.insert(
        {metadata.date,
         {createArticleEntry(metadata), createRSSEntry(metadata)}});
  }

  std::string entries_list;
  std::string feed_list;
  for (const auto &[key, val] : entries_map) {
    entries_list += std::get<0>(val);
    feed_list += std::get<1>(val);
  }

  const fs::path writings_list_path = out_path / "writings.html";
  const fs::path html_template_writing_path =
      site_path / "templates/writing_list.html";

  std::string html_template_writing = readFile(html_template_writing_path);

  size_t pos = html_template_writing.find(target_content);
  html_template_writing.replace(pos, target_content.size(), entries_list);

  writeFile(html_template_writing, writings_list_path);

  // Construct index.html (add last updated and latest article)
  const fs::path home_out_path = out_path / "index.html";

  const fs::path html_template_index_path = site_path / "templates/index.html";

  std::string index_html = readFile(html_template_index_path);

  std::chrono::zoned_time now{
      "America/Toronto",
      floor<std::chrono::seconds>(std::chrono::system_clock::now())};

  std::string last_updated = std::format("{:%a %b %d %Y}", now);
  std::ranges::transform(
      last_updated, last_updated.begin(),
      [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

  std::transform(last_updated.begin(), last_updated.end(), last_updated.begin(),
                 [](unsigned char c) { return std::tolower(c); });

  pos = index_html.find(target_last_updated);
  index_html.replace(pos, target_last_updated.size(), last_updated);

  std::string latest_entry = std::get<0>(entries_map.begin()->second);
  pos = latest_entry.find("<a href=\"", 0) + 9;
  size_t pos2 = latest_entry.find("\">");
  std::string l = latest_entry.substr(pos, pos2 - pos);

  pos = index_html.find(target_latest);
  index_html.replace(pos, target_latest.size(), l);

  writeFile(index_html, home_out_path);

  const fs::path feed_out_path = out_path / "feed.xml";
  const fs::path rss_template_path = site_path / "templates/feed.xml";

  std::string feed_xml = readFile(rss_template_path);

  last_updated = std::format("{:%FT%T%Ez}", now);

  pos = feed_xml.find(atom_date);
  feed_xml.replace(pos, atom_date.size(), last_updated);

  pos = feed_xml.find(atom_feed);
  feed_xml.replace(pos, atom_feed.size(), feed_list);

  writeFile(feed_xml, feed_out_path);

  return 0;
}
