;;; $Id$


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "make"))


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "g++ -o str-int str-int.cc && ./str-int"))


(defun my-save-and-compile ()
  (interactive "")
  (save-buffer 0)
  (compile "cd ~/code/inventory/HQ-2005 && /home/nas/code/palm/allmed-inventory/to-sbt.pl"))


;;; end of emacs.el
