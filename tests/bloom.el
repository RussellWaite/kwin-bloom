;;; bloom.el --- Visual reference for KWin Bloom  -*- lexical-binding: t; -*-

;; Load with M-x load-file. All faces are local to the new buffer.
(with-current-buffer (generate-new-buffer "*Bloom reference*")
  (fundamental-mode)
  (setq-local face-remapping-alist '((default (:background "#000000" :foreground "#ffffff"))))
  (insert "KWin Bloom   |   0 O o   1 I l i   . : ; ,   [] {} ()\n\n")
  (dolist (colour '("#ff0000" "#00ff00" "#0000ff" "#ffff00" "#00ffff" "#ff00ff"
                    "#ff5555" "#50fa7b" "#bd93f9" "#ffffff" "#808080" "#202020"))
    (insert (propertize (concat colour "   iIl 0O .:|  ")
                        'face (list :foreground colour :height 0.85))
            (propertize "if (x < 10) return x + 1;   " 'face (list :foreground colour))
            (propertize "Aa" 'face (list :foreground colour :height 1.5))
            "    "
            (propertize "            " 'face (list :background colour))
            "    white\n"))
  (insert "\n")
  (dotimes (i 64)
    (insert (propertize " " 'face (list :background (format "#%02x0000" (* 4 i))))))
  (insert "\n\n")
  (dotimes (_ 8)
    (insert (propertize "||||" 'face '(:foreground "#ff5555"))
            (propertize "||||" 'face '(:foreground "#50fa7b"))))
  (insert "\n\n" (propertize "                                   \n                                   \n                                   "
                              'face '(:background "#603080")))
  (goto-char (point-min))
  (set-buffer-modified-p nil)
  (read-only-mode 1)
  (switch-to-buffer (current-buffer)))

;;; bloom.el ends here
