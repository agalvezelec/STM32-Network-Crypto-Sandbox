pandoc report.html -o report.pdf --pdf-engine=wkhtmltopdf \
  -V margin-top=0.3in -V margin-bottom=0.2in -V margin-left=0in -V margin-right=0in \  
  -V papersize=a4 \
  --pdf-engine-opt=--disable-smart-shrinking
