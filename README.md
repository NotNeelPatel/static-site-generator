# Static Site Generator

This is a static site generator for my website <https://notneelpatel.xyz>.

## Features

- Uses templates for writings
- Markdown -> HTML conversion via md4c
- Articles with table of contents
- Image caption extraction from alt text
- Last updated info + latest article link on `index.html`
- RSS Atom feed generation

## Building

Create a `build` directory and build with `cmake`

```
mkdir build
cmake -S .. -B . && cmake --build .
```

## Running/Getting Started

Set `SSG_SITE_PATH` to the path of your website's content/templates

Once everything is configured, you can just run `./ssg` and your website
directory should have a directory called `out` with your website built.

```

./ssg

```

### Website Template

For `ssg` to work properly, it expects the same format as
<https://github.com/notneelpatel/notneelpatel.github.io>, which includes the
following tree:

```
├── assets // static asset files
├── static // files that do not change and are put in root of output
│   ├── .htaccess
│   ├── 404.html
│   ├── about.html
│   ├── CNAME
│   └── links.html
├── styles // CSS styles
│   └── root.css
├── templates // Template files, details filled on runtime
│   ├── feed.xml // Atom feed
│   ├── index.html // has a last_updated var
│   ├── writing.html // writing header/footer template
│   └── writing_list.html // list of the writings
└── writings
   └── my-writing.md // markdown file of your writing
```

### Templates

Other documentation/example info is found at
<https://github.com/notneelpatel/notneelpatel.github.io> which is what this
static sight generator was built for.

#### feed.xml

Example:

```
<?xml version="1.0" encoding="utf-8"?>
<feed xmlns="http://www.w3.org/2005/Atom">
  <title>Neel Patel</title>
  <subtitle>Neel Patel's Atom Feed</subtitle>
  <link href="https://notneelpatel.xyz/feed.xml" rel="self" type="application/atom+xml" />
  <link href="https://notneelpatel.xyz/"/>
  <id>https://notneelpatel.xyz/</id>
  <updated>{{ updated }}</updated>
  <author>
    <name>Neel Patel</name>
  </author>
    {{ feed }}
</feed>
```

`{{ updated }}`: RFC-3999 time value in EST (eg: `2026-11-29T15:26:44-05:00`)

`{{ feed }}`: Atom entry list that is generated from the details of `writings`

#### index.html

Example:

```
<p>last updated: {{ last_updated }}</p>
<p>read my <a href="{{ latest }}">latest article</a></p>
```

`{{ last_updated }}`: Current time in the following example time:
`sun nov 29 2026`

`{{ latest }}`: Fetches the latest article based on the date listed in the
writing

#### writing.html

Example:

```
<body>
  <main>
    <header>
    </header>
    <div class="navbar">
    </div>
    <div class="article">
      <div class="article-title">
        <h1>{{ article_title }}</h1>
        <h3>{{ article_date }}</h3>
      </div>
      <hr />
      <div class="article-toc">
        <div class="article-content">{{ article_content }}</div>
        <div class="table-of-contents {{ toc_display }}">
          <div class="img-text-inline toc-header">
            <img src="/assets/images/home/earth.gif" />
            <h3><a href="#top">table of contents</a></h3>
          </div>
          <div class="toc-body">{{ article_toc }}</div>
        </div>
      </div>
      <hr />
    </div>
    <footer>
    </footer>
  </main>
</body>
```

`{{ article_title }}`: The first `h1` found in the article is used as the title

`{{ article_date }}`: The first `h3` found in the article is used as the date,
should be in ISO 8601 format (eg `2026-11-29`) so that sorting can work

`{{ article_content }}`: the actual contents of the article

`{{ toc_display }}`: A CSS class to decide whether the table of contents is
hidden or not (based on whether there are contents to table)

`{{ article_toc }}`: Table of contents generated from `h3` and `h4` elements
found in the article that are not the title or date

#### writing_list.html

Example:

```
<div class="article">
  <div class="article-title">
    <h1>Writings</h1>
  </div>
  <div class="article-content">{{ article_content }}</div>
  <hr />
</div>
```

`{{ article_content }}` reused as a var name but for the list of writings
